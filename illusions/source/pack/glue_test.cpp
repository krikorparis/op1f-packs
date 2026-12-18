// glue_test.cpp: runs illusions.cpp's card functions on a computer with stand-ins for the base (computer only).
// Not a proof that the pack works on the unit (only the unit can say that); it checks the pack's own logic: the drop
// of a clip into layer 1 and layer 2 (the grey click picks the layer), the import over frames, the layer's file and
// its id kept as a more value, a reload from the file after a "restart", layer 2's "auto", the LOOP and EDIT views,
// DRIVE (shift + blue click), the drop watchdogs (a Drop never let go, a drop the unit never finishes), render's
// silence before a note and its sound after, and the page (written as page_*.ppm). v0.3.
// v0.4: the shift page (VOLUME, TUNE slow and fast, PLAY MODE of the drop layer; shift + blue stays the unit's), erase
// (shift + grey click twice; once, or twice too far apart, erases nothing), BWD and TRIG through the card's render, the
// wave outside start..end drawn in grey.
// v0.9: shift + red switches LOOP / EDIT; the wave at the layer's VOLUME (amber past full scale).
// v0.10: TUNE a semitone a detent, a cent pressed; three PLAY MODEs; layer 2 without its sample plays layer 1's way; loop
// points always dotted; LOOP's ochre click: the fades; layer 2 empty: a line, layer 1 taller; SAMPLE RATE as set.
//   g++ -std=gnu++11 -O1 -DOP1F_HOST -I<open-field>/module -include glue_prelude.h glue_test.cpp -o glue_test && ./glue_test
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <map>
#include <string>
#include <vector>
#include "illusions.cpp"

// ---- stand-ins for the base
static int params[8][8], mores[8][34];
static int heard_shift;                                   // v0.10: what an LFO adds to the values render hears
static std::map<std::string, std::vector<unsigned char>> files;
static std::vector<short> buf[8]; static unsigned buf_stereo[8], buf_dropped[8], buf_done[8];
static std::vector<short> lifted; static unsigned lifted_stereo;
static int pending_ticket = 0, ticket_next = 1, pending_slot = -1, frames_until = 0, unit_stalls = 0;
static std::vector<unsigned char> memory_block(16 * 401408 + 64);
static unsigned riding = 0;
static unsigned short fb[224][480];
static int read_budget;
extern "C" {
const Op1fCard op1f_card_illusions = {};
const unsigned op1f_sample_1 = 1, op1f_more_1 = 1, op1f_read_part_1 = 1;
void op1f_log(int, const char*, int, const char* f, ...) { va_list a; va_start(a, f); printf("  log: "); vprintf(f, a); printf("\n"); va_end(a); }
void* op1f_memory(const Op1fCard*, unsigned ask) { return ask == 1 ? (void*)(((size_t)memory_block.data() + 31) & ~(size_t)31) : 0; }
int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
unsigned op1f_riding(const Op1fCard*, unsigned) { return riding; }
int op1f_param_get(const Op1fCard*, unsigned, unsigned p, unsigned i, int* o) { if (p > 7 || i > 7) return OP1F_BAD_NAME; *o = params[p][i]; return 0; }
int op1f_param_heard(const Op1fCard* c, unsigned a, unsigned p, unsigned i, int* o) { const int r = op1f_param_get(c, a, p, i, o); *o += heard_shift; return r; }
int op1f_param_set(const Op1fCard*, unsigned, unsigned p, unsigned i, int v) { params[p][i] = v; return 0; }
int op1f_more_get(const Op1fCard*, unsigned, unsigned p, unsigned i, int* o) { if (p > 7 || i > 33) return OP1F_BAD_NAME; *o = mores[p][i]; return 0; }
int op1f_more_set(const Op1fCard*, unsigned, unsigned p, unsigned i, int v) { mores[p][i] = v; return 0; }
int op1f_sample_get(const Op1fCard*, unsigned p, Op1fSample* s) {
    if (p > 7) return OP1F_BAD_NAME;
    s->bytes = 36; s->data = buf[p].empty() ? 0 : buf[p].data(); s->stereo = buf_stereo[p]; s->room = 529200; s->capacity = 529200;
    s->dropped = buf_dropped[p]; s->ticket = 0; s->done = buf_done[p]; s->answer = (int)buf_dropped[p]; return 0;
}
int op1f_sample_drop(const Op1fCard*, unsigned, unsigned p) {
    if (pending_ticket) return OP1F_BUSY;
    if (lifted.empty()) return OP1F_EMPTY;
    pending_ticket = ticket_next++; pending_slot = (int)p; frames_until = 3; return pending_ticket;
}
int op1f_write(const Op1fCard*, unsigned, const char* name, const void* d, unsigned n) { files[name].assign((const unsigned char*)d, (const unsigned char*)d + n); return (int)n; }
int op1f_read_part(const Op1fCard*, unsigned, const char* name, unsigned off, void* out, unsigned n) {
    auto it = files.find(name); if (it == files.end()) return OP1F_NO_FILE;
    if ((int)n > read_budget) return OP1F_NOT_NOW;
    read_budget -= (int)n;
    if (off >= it->second.size()) return 0;
    unsigned m = std::min<unsigned>(n, (unsigned)it->second.size() - off); memcpy(out, it->second.data() + off, m); return (int)m;
}
void op1f_paint_box(void*, int x, int y, int w, int h, unsigned c) { for (int j = y; j < y + h; ++j) for (int i = x; i < x + w; ++i) if (i >= 0 && i < 480 && j >= 0 && j < 224) fb[j][i] = (unsigned short)c; }
int op1f_paint_text(void*, int x, int y, const char* t, unsigned c, int s) { int n = (int)strlen(t); op1f_paint_box(0, x, y, (6 * n - 1) * s, 7 * s, c); return (6 * n - 1) * s; }
void op1f_paint_block(void*, int x, int y, int w, int h, const unsigned short* p, int stride, int key) { for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) if (x + i >= 0 && x + i < 480 && y + j >= 0 && y + j < 224 && (key < 0 || p[j * stride + i] != key)) fb[y + j][x + i] = p[j * stride + i]; }
int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
const unsigned op1f_hold_1 = 1;
}

static void frame(int shift = 0) {
    // the unit's drop: a few frames after the ask, the lifted clip lands in the sound's sample
    if (pending_ticket && !unit_stalls && --frames_until == 0) {
        buf[pending_slot] = lifted; buf_stereo[pending_slot] = lifted_stereo; buf_dropped[pending_slot] = (unsigned)(lifted.size() / (lifted_stereo + 1));
        buf_done[pending_slot] = (unsigned)pending_ticket; pending_ticket = 0;
    }
    read_budget = 256 << 10;
    memset(fb, 0, sizeof fb);
    Op1fFrame f = {}; f.bytes = 40; f.page = &op1f_card_illusions; f.canvas = (void*)1; f.shift = (unsigned)shift;
    illusions_frame(&f);
}
static int key(unsigned k, unsigned what, int shift = 0) { Op1fInput e = {}; e.bytes = 40; e.what = what; e.key = k; e.mine = 1; e.shift = (unsigned)shift; e.thread = OP1F_KEY_THREAD; return illusions_input(&e); }
static int turn(unsigned knob, int t, int shift = 0) { Op1fInput e = {}; e.bytes = 40; e.what = OP1F_TURN; e.key = knob; e.turn = t; e.mine = 1; e.shift = (unsigned)shift; e.thread = OP1F_KEY_THREAD; return illusions_input(&e); }
static void ppm(const char* name) {
    FILE* f = fopen(name, "wb"); fprintf(f, "P6 480 224 255\n");
    for (int y = 0; y < 224; ++y) for (int x = 0; x < 480; ++x) { unsigned p = fb[y][x]; unsigned char c[3] = {(unsigned char)((p >> 11) << 3), (unsigned char)(((p >> 5) & 63) << 2), (unsigned char)((p & 31) << 3)}; fwrite(c, 1, 3, f); }
    fclose(f);
}
static double render_note(unsigned slot, int frames_out, double* peak) {
    static IlVoice v; static int out[256]; Op1fVoiceBlockMore b = {};
    b.block.bytes = 60; b.block.slot = slot; b.block.frames = 128; b.block.rate = 88200; b.block.out = out; b.block.values = params[slot];
    b.block.step = 21426141u / 2 * 2; b.block.state = &v; b.more = mores[slot]; b.more_count = 34;   // v0.15: OUTPUT, v0.17: AUTO PAN, v0.18: the modulation
    double e = 0; *peak = 0;
    for (int n = 0; n < frames_out; ++n) {
        b.block.events = n == 0 ? (OP1F_VOICE_FRESH) : (n == 2 ? OP1F_VOICE_BEGINS : 0);
        illusions_render(&b.block);
        for (int i = 0; i < 256; ++i) { const double s = out[i] / 2147483648.0; e += s * s; if (fabs(s) > *peak) *peak = fabs(s); if (n < 2 && out[i]) return -1; }
    }
    return sqrt(e / (frames_out * 256.0));
}
static int fails = 0;
#define CHECK(c, ...) do { if (c) printf("ok    "); else { printf("FAIL  "); ++fails; } printf(__VA_ARGS__); printf("\n"); } while (0)

int main() {
    // the sounds: slot 0 rides illusions with the recipe's starts; slot 3 holds a stereo clip of the unit's
    const int starts[8] = {80, 0, 7, 50, 129 - 34 /* v0.15: SAMPLE RATE 95 = 34 us */, 0, 0, 0}, mstarts[28] = {0, 0, 0, 4095, 255, 0, 0, 4095, 255, 0, 0, 0, 0, 4095, 255, 0, 0, 4095, 255, 0, 0, 49, 0, 0, 49, 0, 0, 0};
    for (int s = 0; s < 8; ++s) { for (int i = 0; i < 8; ++i) params[s][i] = starts[i]; for (int i = 0; i < 28; ++i) mores[s][i] = mstarts[i]; }
    riding = 1u;
    illusions_shown(0, OP1F_SHOWN_UP);
    for (int i = 0; i < 44100; ++i) { lifted.push_back((short)(20000 * sin(i * 0.0627) * exp(-i / 20000.0))); }
    lifted_stereo = 0;
    for (int i = 0; i < 2 * 22050; ++i) buf[3].push_back((short)(12000 * sin(i * 0.02)));
    buf_stereo[3] = 1; buf_dropped[3] = 22050; buf_done[3] = 0;
    for (int i = 0; i < 4; ++i) frame();
    double pk; CHECK(render_note(0, 8, &pk) == 0.0, "no layer yet: the voice is silent");
    // Drop into layer 1
    CHECK(key(KEY_DROP, OP1F_DOWN) == 1 && quiet[0] == 1, "Drop's down taken, the sound fading");
    CHECK(key(KEY_DROP, OP1F_UP) == 1 && drop_ticket > 0, "Drop's up asks the unit (ticket %d)", (int)drop_ticket);
    int n = 0; while ((job.kind != JOB_NONE || drop_ticket) && n < 2000) { frame(); ++n; }
    CHECK(lay_frames[0] > 0 && mores[0][M_ID1] != 0, "layer 1 imported in %d frames: %u frames at %u us, id %04x", n, (unsigned)lay_frames[0], (unsigned)lay_st[0], mores[0][M_ID1]);
    CHECK(lay_frames[0] == 29412 || lay_frames[0] == 29413, "1 s at 34 us gives 29,412 codes (got %u)", (unsigned)lay_frames[0]);
    char name[12]; file_name(name, (u32)mores[0][M_ID1]);
    CHECK(files.count(name) && files[name].size() == 16 + lay_frames[0], "its file %s holds the header and the codes", name);
    CHECK(quiet[0] == 0, "the sound plays again");
    frame(); ppm("page_layer1.ppm");
    double r = render_note(0, 100, &pk); CHECK(r > 0.01, "a note sounds: rms %.3f, peak %.3f (layer 2 at auto doubles layer 1)", r, pk);
    // a grey click: the next Drop goes into layer 2, at another rate (shift on Drop no longer matters)
    CHECK(key(CLICK_GREY, OP1F_DOWN) == 1 && drop_target == 1, "a grey click makes layer 2 the drop layer"); key(CLICK_GREY, OP1F_UP);
    frame(); ppm("page_target2.ppm");
    params[0][P_RATE] = 129 - 60;                       // v0.15: the value turned the other way: 69 = 60 us
    key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP);
    n = 0; while ((job.kind != JOB_NONE || drop_ticket) && n < 2000) { frame(); ++n; }
    CHECK(lay_frames[1] > 0 && lay_st[1] == 60 && mores[0][M_ID2] != 0, "layer 2 imported at 60 us: %u frames", (unsigned)lay_frames[1]);
    CHECK(lay_st[0] == 34, "layer 1 keeps its own rate");
    CHECK(key(CLICK_GREY, OP1F_DOWN) == 1 && drop_target == 0, "another grey click: layer 1 again"); key(CLICK_GREY, OP1F_UP);
    CHECK(out_edit == 1, "v0.17: the main view's red knob starts on OUTPUT");
    // the restart: everything of the pack's memory forgotten, the sound's values kept: both layers back from their files
    for (int i = 0; i < 16; ++i) { lay_frames[i] = 0; have[i].valid = 0; }
    memset(memory_block.data(), 0, memory_block.size());
    n = 0; do { frame(); ++n; } while ((job.kind != JOB_NONE || lay_frames[0] == 0 || lay_frames[1] == 0) && n < 200);
    CHECK(lay_frames[0] > 0 && lay_frames[1] > 0 && lay_st[0] == 34 && lay_st[1] == 60, "after a restart both layers read back from their files in %d frames", n);
    // LOOP view: coarse (pages) and fine (frames, shift), zoom
    CHECK(key(CLICK_RED, OP1F_DOWN_SHIFT, 1) == 1 && loop_view == VIEW_EDIT, "v0.17: shift + red click opens EDIT"); key(CLICK_RED, OP1F_UP, 1);
    CHECK(key(CLICK_RED, OP1F_DOWN_SHIFT, 1) == 1 && loop_view == VIEW_LOOP, "v0.17: a second shift + red click goes to LOOP"); key(CLICK_RED, OP1F_UP, 1);
    turn(0, 3 * 1024); turn(1, -1024); frame();
    CHECK(mores[0][mi(0, F_LSTART)] == 48 && mores[0][mi(0, F_LEND)] * 256 + mores[0][mi(0, F_LEND) + 1] == (int)lay_frames[0] - 1 - 256,
          "LOOP turns: loop start 1 = page %d (3 detents at once: x16), loop end 1 one page under the last frame", mores[0][mi(0, F_LSTART)]);
    { Op1fInput e = {}; e.bytes = 40; e.what = OP1F_TURN; e.key = 0; e.turn = 1024; e.mine = 1; e.shift = 1; e.thread = OP1F_KEY_THREAD; illusions_input(&e); }
    frame(1); ppm("page_loop_zoom.ppm");
    CHECK(mores[0][mi(0, F_LSTART) + 1] == 1 && zoom_knob == 0, "shift + blue: loop start 1 one frame on (fine %d), zoomed", mores[0][mi(0, F_LSTART) + 1]);
    key(CLICK_BLUE, OP1F_DOWN); key(CLICK_BLUE, OP1F_UP); frame();
    CHECK(mores[0][mi(0, F_LOOP)] == 1, "a blue click turns layer 1's loop on");
    mores[0][mi(0, F_LSTART)] = 10; mores[0][mi(0, F_LSTART) + 1] = 0; mores[0][mi(0, F_LEND)] = 40; mores[0][mi(0, F_LEND) + 1] = 255; frame(); ppm("page_loop.ppm");
    r = render_note(0, 2000, &pk); CHECK(r > 0.005, "a held note keeps sounding on the loop past the sample's end: rms %.4f", r);
    key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1);
    CHECK(!loop_view && turn(0, 1024) == 0, "v0.17: shift + red click in LOOP goes back to the main view; the knobs are the unit's again");
    // EDIT view (v0.11: the first red click); start 1 moved on, the note starts there; end 2 brought in
    CHECK(key(CLICK_RED, OP1F_DOWN) == 1 && loop_view == VIEW_NONE, "v0.17: a red click on the main view opens nothing (it switches OUTPUT / LAYER MIX)"); key(CLICK_RED, OP1F_UP);
    CHECK(key(CLICK_RED, OP1F_DOWN_SHIFT, 1) == 1 && loop_view == VIEW_EDIT, "shift + red click opens EDIT"); key(CLICK_RED, OP1F_UP, 1);
    turn(0, 2 * 1024); turn(3, -1024); frame();
    CHECK(mores[0][mi(0, F_START)] == 8 && mores[0][mi(1, F_END)] * 256 + mores[0][mi(1, F_END) + 1] == (int)lay_frames[1] - 1 - 256,
          "EDIT turns: start 1 = page %d (2 detents: x4), end 2 one page under layer 2's last frame", mores[0][mi(0, F_START)]);
    { IlLayer L; spans_of(mores[0], 28, 0, lay_frames[0], &L); CHECK(L.play_start == 8 * 256 && L.loop_start == 10 * 256 && L.loop_end == 41 * 256, "layer 1 plays from frame %u, loops %u..%u", L.play_start, L.loop_start, L.loop_end); }
    mores[0][mi(0, F_LOOP)] = 0;
    { static IlVoice v; static int out[256]; Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.out = out; b.block.values = params[0];
      b.block.step = 21426141u; b.block.state = &v; b.more = mores[0]; b.more_count = 30; b.block.events = OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS; illusions_render(&b.block);
      CHECK(v.idx[0] >= 8u * 256u && v.idx[0] < 8u * 256u + 256u, "a note starts at start 1 (oscillator 1 at frame %u after a block)", v.idx[0]); }
    { Op1fInput e = {}; e.bytes = 40; e.what = OP1F_TURN; e.key = 1; e.turn = -1024; e.mine = 1; e.shift = 1; e.thread = OP1F_KEY_THREAD; illusions_input(&e); }
    frame(1); ppm("page_edit_zoom.ppm"); frame(0); ppm("page_edit.ppm");
    key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1);
    CHECK(loop_view == VIEW_LOOP, "v0.17: shift + red click in EDIT goes to LOOP");
    CHECK(key(CLICK_RED, OP1F_DOWN) == 1 && loop_view == VIEW_LOOP && fade_edit, "v0.17: a red click in LOOP: the fades"); key(CLICK_RED, OP1F_UP);
    key(CLICK_RED, OP1F_DOWN); key(CLICK_RED, OP1F_UP);
    CHECK(!fade_edit, "v0.17: a red click again: the loop starts");
    key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1);
    CHECK(!loop_view, "v0.17: shift + red click in LOOP: the main view");
    frame(1); ppm("page_shift.ppm");
    // DRIVE: +8 dB makes the next import 8 dB hotter (the clip at its own level, no normalising). A quiet clip (-30 dBFS),
    // which stays below the Mirage input's clipping at DRIVE 0 (v0.3: v0.2's +12) and at +8.
    { const unsigned char* d = (const unsigned char*)op1f_memory(0, 1) + 16;
      params[0][P_RATE] = 129 - 34; lifted.clear(); for (int i = 0; i < 44100; ++i) lifted.push_back((short)(1036 * sin(i * 0.0627) * exp(-i / 20000.0)));
      key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP); { int k = 0; while ((job.kind != JOB_NONE || drop_ticket) && k < 2000) { frame(); ++k; } }
      double e0 = 0; for (unsigned i = 0; i < 4000; ++i) e0 += (d[i] - 128.0) * (d[i] - 128.0);
      CHECK(key(CLICK_OCHRE, OP1F_DOWN) == 0 && loop_view == VIEW_NONE, "an ochre click is the unit's again");
      CHECK(key(CLICK_BLUE, OP1F_DOWN) == 0 && loop_view == VIEW_NONE, "a plain blue click does not open DRIVE");
      CHECK(key(CLICK_BLUE, OP1F_DOWN_SHIFT, 1) == 1 && loop_view == VIEW_INPUT, "shift + blue click opens DRIVE"); key(CLICK_BLUE, OP1F_UP);
      CHECK(turn(0, 8 * 1024) == 1, "INPUT takes blue (DRIVE) (v0.17: grey AUTO PAN, v0.18: red the modulation, tested below)"); frame();
      CHECK(turn(1, 1024) == 1, "INPUT takes ochre (the stereo cut's channel)"); frame();
      CHECK(mores[0][M_FOLD] == FOLD_L, "stereo cut: l"); frame(); ppm("page_drive.ppm"); turn(1, -1024); frame();
      CHECK(mores[0][M_FOLD] == FOLD_MIX, "stereo cut: l + r again");
      CHECK(mores[0][M_DRIVE] == 8, "drive +%d dB", mores[0][M_DRIVE]);
      CHECK(key(CLICK_BLUE, OP1F_DOWN) == 1 && loop_view == VIEW_NONE, "a blue click closes DRIVE"); key(CLICK_BLUE, OP1F_UP);
      lifted.clear(); for (int i = 0; i < 44100; ++i) lifted.push_back((short)(1036 * sin(i * 0.0627) * exp(-i / 20000.0)));
      key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP); int k = 0; while ((job.kind != JOB_NONE || drop_ticket) && k < 2000) { frame(); ++k; }
      double e1 = 0; for (unsigned i = 0; i < 4000; ++i) e1 += (d[i] - 128.0) * (d[i] - 128.0);
      CHECK(fabs(10 * log10(e1 / e0) - 8.0) < 0.6, "the same clip imported at +8 dB comes in %.2f dB hotter", 10 * log10(e1 / e0)); }
    // v0.5: a stereo cut comes in as a mono layer: L + R, L or R. The cut: L a sine, R silent; then L silent, R the sine
    { const unsigned char* d = (const unsigned char*)op1f_memory(0, 1) + 16;
      double e[3]; const int folds[3] = {FOLD_MIX, FOLD_L, FOLD_R};
      for (int f = 0; f < 3; ++f) {
          lifted.clear(); for (int i = 0; i < 22050; ++i) { lifted.push_back((short)(1000 * sin(i * 0.0627))); lifted.push_back(0); }
          lifted_stereo = 1; mores[0][M_FOLD] = folds[f];
          key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP); int k = 0; while ((job.kind != JOB_NONE || drop_ticket) && k < 2000) { frame(); ++k; }
          e[f] = 0; for (unsigned i = 2000; i < 12000; ++i) e[f] += (d[i] - 128.0) * (d[i] - 128.0);
          CHECK(lay_stereo[0] == 0 && lay_frames[0] > 14000 && lay_frames[0] < 15000, "stereo cut, fold %d: layer 1 mono, %u frames (22,050 stereo frames at 34 us)", folds[f], (unsigned)lay_frames[0]);
      }
      CHECK(fabs(10 * log10(e[0] / e[1]) + 6.02) < 0.5 && e[2] < e[1] * 1e-3, "L + R is L at -%.2f dB; R alone (silent here) %.1f dB under L", -10 * log10(e[0] / e[1]), 10 * log10(e[2] / e[1]));
      lifted_stereo = 0; mores[0][M_FOLD] = FOLD_MIX;
      // a stereo layer file of v0.4 loads as mono, (L + R) / 2
      std::vector<unsigned char> f(16 + 2 * 1000); memcpy(f.data(), "ILM1", 4); f[4] = 1000 & 255; f[5] = 1000 >> 8; f[8] = 1; f[9] = 34;
      for (int i = 0; i < 1000; ++i) { f[16 + 2 * i] = 200; f[16 + 2 * i + 1] = 101; }
      files["0abc.ilm"] = f; mores[0][M_ID2] = 0xabc; int k = 0; do { frame(); ++k; } while ((job.kind != JOB_NONE || lay_frames[1] != 1000) && k < 50);
      const unsigned char* d2 = (const unsigned char*)op1f_memory(0, 1) + 401408 + 16;
      CHECK(lay_frames[1] == 1000 && lay_stereo[1] == 0 && d2[0] == 151 && d2[999] == 151, "a stereo file loads as a mono layer: %u frames, code %u (= (200 + 101 + 1) / 2)", (unsigned)lay_frames[1], d2[0]); }
    // v0.4: the shift page, for the drop layer (layer 1 here)
    CHECK(drop_target == 0 && turn(0, 1024, 1) == 0, "shift + blue stays the unit's (SAMPLE RATE)");
    CHECK(turn(2, 3 * 1024, 1) == 1, "shift + grey is the page's"); frame();
    CHECK(mores[0][vi(0, V_VOL)] == 52, "v0.11 VOLUME 1 on the grey knob: three detents, +3 dB (value %d)", mores[0][vi(0, V_VOL)]);
    turn(1, 1024, 1); frame(); turn(1, 2 * 1024, 1); frame();
    CHECK(mores[0][vi(0, V_TUNE)] == 300, "v0.11 TUNE 1 on the ochre knob: a semitone a detent: three detents, +3 st (%d)", mores[0][vi(0, V_TUNE)]);
    CHECK(key(CLICK_OCHRE, OP1F_DOWN_SHIFT, 1) == 1 && tune_fine, "v0.11: shift + ochre click: TUNE fine"); key(CLICK_OCHRE, OP1F_UP, 1);
    turn(1, 1024, 1); frame(); turn(1, -3 * 1024, 1); frame(1); ppm("page_tune_fine.ppm");
    CHECK(mores[0][vi(0, V_TUNE)] == 298 && !erase_armed, "v0.11 TUNE 1 fine: a cent a detent: +1 -3 cents (%d)", mores[0][vi(0, V_TUNE)]);
    key(CLICK_OCHRE, OP1F_DOWN_SHIFT, 1); key(CLICK_OCHRE, OP1F_UP, 1); turn(1, 1024, 1); frame();
    CHECK(!tune_fine && mores[0][vi(0, V_TUNE)] == 398, "v0.11: shift + ochre click again: semitones (%d)", mores[0][vi(0, V_TUNE)]);
    { params[0][P_RATE] = 50; frame(1); static unsigned short a[224][480]; memcpy(a, fb, sizeof a);
      heard_shift = 9; frame(1); const int same = !memcmp(a, fb, sizeof a); heard_shift = 0;
      heard_shift = 9; frame(0); static unsigned short c[224][480]; memcpy(c, fb, sizeof c); heard_shift = 0; frame(0); const int main_moves = memcmp(c, fb, sizeof c) != 0;
      CHECK(same && main_moves, "v0.10 SAMPLE RATE (shift page) drawn as set: the same picture with an LFO's +9 heard; the main view still shows what is heard"); }
    mores[0][vi(0, V_TUNE)] = 202;
    turn(3, 1024, 1); frame();
    CHECK(mores[0][vi(0, V_MODE)] == IL_BWD && mores[0][vi(1, V_MODE)] == IL_FWD, "PLAY MODE 1: one detent, bwd; layer 2's untouched");
    turn(3, 4 * 1024, 1); frame();
    CHECK(mores[0][vi(0, V_MODE)] == 2, "v0.10 PLAY MODE 1: three modes, held at fwdbwd (%d)", mores[0][vi(0, V_MODE)]);
    turn(3, -1024, 1); frame();
    frame(1); ppm("page_shift_v4.ppm");
    { char t[16]; tune_text(t, 202); char u[16]; tune_text(u, -150); char w[16]; vol_text(w, 0); char x2[16]; vol_text(x2, 73);
      CHECK(!strcmp(t, "+2st +2c") && !strcmp(u, "-1st -50c") && !strcmp(w, "-inf") && !strcmp(x2, "+24db"), "the values' texts: %s, %s, %s, %s", t, u, w, x2); }
    CHECK(turn(1, 1024, 0) == 0, "without shift the ochre knob is the unit's (RESO)");
    CHECK(key(CLICK_OCHRE, OP1F_DOWN) == 0 && !tune_fine, "v0.11: a plain ochre click is still the unit's");
    // BWD through the card's render: the note starts at layer 1's last frame played
    mores[0][vi(0, V_TUNE)] = 0;
    { static IlVoice v; static int out[256]; Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.out = out; b.block.values = params[0];
      b.block.step = 21426141u; b.block.state = &v; b.more = mores[0]; b.more_count = 30; b.block.events = OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS; illusions_render(&b.block);
      IlLayer L; spans_of(mores[0], 28, 0, lay_frames[0], &L);
      CHECK(v.dir[0] == -1 && v.idx[0] < L.play_end && v.idx[0] > L.play_end - 256u, "BWD: the note runs backwards from frame %u (end %u)", v.idx[0], L.play_end);
      // v0.10: TRIG is gone: a value 4 of an older sound plays fwd, LOOP on keeps it sounding
      mores[0][vi(0, V_MODE)] = 4; mores[0][mi(0, F_LOOP)] = 1; mores[0][mi(0, F_LSTART)] = 0; mores[0][mi(0, F_LSTART) + 1] = 0; mores[0][mi(0, F_LEND)] = 4; mores[0][mi(0, F_LEND) + 1] = 0;
      mores[0][mi(0, F_START)] = 0; mores[0][mi(0, F_START) + 1] = 0; mores[0][M_ID2] = mores[0][M_ID2];
      b.block.events = OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS; illusions_render(&b.block); b.block.events = 0;
      for (int k = 0; k < 3000 && v.on[0]; ++k) illusions_render(&b.block);
      CHECK(v.on[0], "v0.10: an older sound's trig (4) plays fwd: with LOOP on, still sounding");
      // v0.10: layer 2 without its own sample plays layer 1's sample its way: BWD on layer 1, layer 2 backwards too
      { const unsigned keep2 = lay_frames[1]; lay_frames[1] = 0; mores[0][vi(0, V_MODE)] = 1; mores[0][vi(1, V_MODE)] = 0;
        b.block.events = OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS; illusions_render(&b.block); b.block.events = 0;
        CHECK(v.dir[0] == -1 && v.dir[1] == -1 && v.idx[1] > v.idx[0] - 400u, "v0.10: layer 2 without its sample: backwards with layer 1 (dir %d %d, at %u %u)", v.dir[0], v.dir[1], v.idx[0], v.idx[1]);
        lay_frames[1] = keep2; }
      mores[0][vi(0, V_MODE)] = IL_FWD; b.block.events = OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS; illusions_render(&b.block); b.block.events = 0;
      for (int k = 0; k < 3000 && v.on[0]; ++k) illusions_render(&b.block);
      CHECK(v.on[0], "FWD with the same LOOP: still sounding after 3000 blocks");
      mores[0][mi(0, F_LOOP)] = 0; }
    // the wave outside start..end in grey: start 1 moved to page 40
    mores[0][mi(0, F_START)] = 40; frame();
    { int off = 0, on = 0; for (int y = WAVE1_Y; y < WAVE1_Y + WAVE_H; ++y) for (int x = WAVE_X; x < WAVE_X + WAVE_W; ++x) { if (fb[y][x] == (unsigned short)OFF_FILL || fb[y][x] == (unsigned short)OFF_INK) ++off; if (fb[y][x] == (unsigned short)CONCRETE || (fb[y][x] == (unsigned short)INK && y != WAVE1_Y + WAVE_H / 2 && x > WAVE_X && x < WAVE_X + WAVE_W - 1 && y > WAVE1_Y && y < WAVE1_Y + WAVE_H - 1)) ++on; }   // v0.14: the plugin's greys (the mass, its outline; not the centre dots or the slab's edge)
      CHECK(off > 20 && on > 20, "layer 1's wave: %d grey pixels before start, %d blue after it", off, on); }
    ppm("page_grey_start.ppm");
    mores[0][mi(0, F_START)] = 0;
    // v0.9: the wave at the layer's VOLUME: past full scale in ochre; -inf flat; 0 dB never past full scale
    { auto count = [](unsigned short c) { int n = 0; for (int y = WAVE1_Y; y < WAVE1_Y + WAVE_H; ++y) for (int x = WAVE_X; x < WAVE_X + WAVE_W; ++x) if (fb[y][x] == c) ++n; return n; };
      auto rows = []() { int top = 999, bottom = -1; for (int y = WAVE1_Y; y < WAVE1_Y + WAVE_H; ++y) for (int x = WAVE_X + 20; x < WAVE_X + WAVE_W - 20; ++x) if (fb[y][x] == (unsigned short)CONCRETE || fb[y][x] == (unsigned short)HOT_FILL) { if (y < top) top = y; if (y > bottom) bottom = y; } return bottom - top + 1; };
      const int keep = mores[0][vi(0, V_VOL)];
      { unsigned char* d = (unsigned char*)op1f_memory(0, 1) + 16; for (unsigned i = 0; i < lay_frames[0]; ++i) d[i] = (unsigned char)(128 + 120 * sin(i * 0.05)); view_key[0] = 1; }   // a loud sine (layer 1 held the silent R)
      mores[0][vi(0, V_VOL)] = 49; frame(); const int hot0 = count((unsigned short)HOT_FILL), h0 = rows();
      mores[0][vi(0, V_VOL)] = 73; frame(); const int hot24 = count((unsigned short)HOT_FILL), h24 = rows(); ppm("page_boost.ppm");
      mores[0][vi(0, V_VOL)] = 37; frame(); const int h12 = rows();
      mores[0][vi(0, V_VOL)] = 0; frame(); const int hinf = rows();
      CHECK(hot0 == 0 && hot24 > 50 && h24 > h0 && h12 < h0 && hinf <= 1, "v0.9 the wave at VOLUME: 0 dB %d rows, none past full scale; +24 dB %d rows, %d amber pixels; -12 dB %d rows; -inf %d", h0, h24, hot24, h12, hinf);
      mores[0][vi(0, V_VOL)] = keep; frame(); }
    // v0.10: the loop's points always shown, dotted, in the lighter tones of the knobs' colours (main view too); the start
    // and end in the knobs' colours; the loop's span and its crossfade zone when it is on
    { auto count = [](unsigned short c) { int n = 0; for (int y = WAVE1_Y; y < WAVE1_Y + WAVE_H; ++y) for (int x = WAVE_X; x < WAVE_X + WAVE_W; ++x) if (fb[y][x] == c) ++n; return n; };
      mores[0][mi(0, F_LOOP)] = 0; mores[0][mi(0, F_LSTART)] = 10; mores[0][mi(0, F_LSTART) + 1] = 0; mores[0][mi(0, F_LEND)] = 30; mores[0][mi(0, F_LEND) + 1] = 0;
      frame(); const int main_off = count((unsigned short)LIGHT[0]) + count((unsigned short)LIGHT[1]), se = count((unsigned short)KNOB_COLOUR[0]) + count((unsigned short)KNOB_COLOUR[1]);
      key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1); key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1); frame(); const int loop_off = count((unsigned short)LIGHT[0]) + count((unsigned short)LIGHT[1]); ppm("page_loop_off.ppm");
      mores[0][mi(0, F_LOOP)] = 1; frame(); int span = 0; for (int x = WAVE_X; x < WAVE_X + WAVE_W; ++x) if (fb[WAVE1_Y + WAVE_H - 5][x] == (unsigned short)INK) ++span;   // v0.14: the loop's dimension line
      const int fz0 = count((unsigned short)FADE_FILL);
      CHECK(key(CLICK_RED, OP1F_DOWN) == 1 && fade_edit, "v0.17 LOOP: a red click turns the loop starts' knobs to the fades"); key(CLICK_RED, OP1F_UP);
      turn(0, 1024); frame(); turn(0, 3 * 1024); frame(); turn(2, 1024); frame();
      CHECK(mores[0][M_FADE] == 16 && mores[0][M_FADE + 1] == 1 && pos_of(mores[0], 0, F_LSTART) == 10u * 256u, "v0.10 LOOP fades: blue fade 1 (+1, then fast +15: %d), grey fade 2 (%d); the loop start stays", mores[0][M_FADE], mores[0][M_FADE + 1]);
      frame(); const int fz = count((unsigned short)FADE_FILL); ppm("page_loop_fade.ppm");
      key(CLICK_RED, OP1F_DOWN); key(CLICK_RED, OP1F_UP); turn(0, 1024); frame();
      CHECK(!fade_edit && mores[0][M_FADE] == 16 && pos_of(mores[0], 0, F_LSTART) == 11u * 256u, "v0.17 LOOP: a red click again: the blue knob moves loop start 1 again");
      key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1);
      CHECK(main_off > 20 && se > 20 && loop_off > 20 && span > 30 && fz0 == 0 && fz > 100, "v0.10: loop points dotted on the main view (%d px) and in LOOP (%d), start / end in the knobs' colours (%d), span %d px, crossfade shading %d then %d px", main_off, loop_off, se, span, fz0, fz);
      mores[0][mi(0, F_LOOP)] = 0; mores[0][M_FADE] = mores[0][M_FADE + 1] = 0; frame(); }
    // v0.10: layer 2 without a sample of its own: layer 1 taller, layer 2 a line ("drop here" beside its number when chosen)
    { const unsigned keep2 = lay_frames[1]; lay_frames[1] = 0; frame(); const unsigned short c = fb[WAVE1_Y + 70][WAVE_X + 200];
      CHECK(c != 0, "v0.10: layer 2 empty: layer 1's box reaches row %d", WAVE1_Y + 70);
      key(CLICK_GREY, OP1F_DOWN); key(CLICK_GREY, OP1F_UP); frame(); ppm("page_layer2_empty.ppm");
      int dropping = 0; for (int x = 16; x < 80; ++x) if (fb[STRIP2_Y + 4][x] == (unsigned short)WHITE) ++dropping;
      turn(3, 1024, 1); frame();
      CHECK(dropping > 10 && mores[0][vi(1, V_MODE)] == 0, "v0.10: \"drop here\" beside layer 2's number when chosen; its PLAY MODE not turned (it plays layer 1's way)");
      key(CLICK_GREY, OP1F_DOWN); key(CLICK_GREY, OP1F_UP); lay_frames[1] = keep2; frame(); }
    // erase: one shift + grey click arms, a second one erases; once alone, or two 200 frames apart, do not
    mores[0][mi(0, F_LOOP)] = 1; mores[0][mi(0, F_START)] = 12; mores[0][mi(0, F_END)] = 30; mores[0][vi(0, V_VOL)] = 60; mores[0][vi(0, V_TUNE)] = 300; mores[0][vi(0, V_MODE)] = IL_PPF;
    const int id1 = mores[0][M_ID1];
    CHECK(key(CLICK_GREY, OP1F_DOWN_SHIFT, 1) == 1 && drop_target == 0, "shift + grey click taken, the drop layer unchanged"); key(CLICK_GREY, OP1F_UP, 1);
    frame(1); ppm("page_erase_armed.ppm");
    CHECK(erase_armed && mores[0][M_ID1] == id1 && lay_frames[0] > 0, "one click: armed, nothing erased");
    for (int i = 0; i < 200; ++i) frame();
    key(CLICK_GREY, OP1F_DOWN_SHIFT, 1); key(CLICK_GREY, OP1F_UP, 1); frame();
    CHECK(mores[0][M_ID1] == id1 && lay_frames[0] > 0 && erase_armed, "a second click 200 frames later: armed again, nothing erased");
    key(CLICK_GREY, OP1F_DOWN_SHIFT, 1); key(CLICK_GREY, OP1F_UP, 1); frame(); frame();
    { char nm[12]; file_name(nm, (u32)id1);
      CHECK(mores[0][M_ID1] == 0 && lay_frames[0] == 0 && files.count(nm), "two clicks: layer 1 erased (its id 0, no frames), its file %s still there", nm);
      bool starts_back = true; for (int i = 0; i < 9; ++i) if (mores[0][i] != mstarts[i]) starts_back = false;
      CHECK(starts_back && mores[0][vi(0, V_VOL)] == 49 && mores[0][vi(0, V_TUNE)] == 0 && mores[0][vi(0, V_MODE)] == IL_FWD && mores[0][M_ID2] == 0xabc,
            "v0.5: layer 1's loop, start, end, VOLUME, TUNE, MODE back to their starts; layer 2 untouched"); }
    frame(); ppm("page_erased.ppm");
    for (int i = 0; i < 5; ++i) frame();
    CHECK(lay_frames[0] == 0 && job.kind == JOB_NONE, "and it stays erased (nothing reloads it)");
    // a refused drop
    lifted.clear(); key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP);
    CHECK(drop_refused == OP1F_EMPTY && quiet[0] == 0, "nothing lifted: the drop is refused and said");
    frame(); ppm("page_refused.ppm");
    // the watchdogs: a Drop whose up never comes; a drop the unit never finishes
    lifted.assign(4410, 1000); drop_refused = 0;
    key(KEY_DROP, OP1F_DOWN);
    for (int i = 0; i < 605; ++i) frame();
    CHECK(quiet[0] == 0, "a Drop held 600 frames without its up: the sound plays again");
    key(KEY_DROP, OP1F_UP); unit_stalls = 1;
    for (int i = 0; i < 605 && drop_ticket; ++i) frame();
    CHECK(drop_ticket == 0 && quiet[0] == 0 && drop_refused == IL_NO_ANSWER, "a drop the unit never finishes is given up after 600 frames");
    frame(); ppm("page_no_answer.ppm");
    unit_stalls = 0; pending_ticket = 0;
    key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP);
    CHECK(drop_ticket > 0, "and the next Drop is taken (ticket %d)", (int)drop_ticket);
    n = 0; while ((job.kind != JOB_NONE || drop_ticket) && n < 2000) { frame(); ++n; }
    CHECK(lay_frames[0] > 0 && drop_refused == 0, "that drop lands in layer 1 (%u frames)", (unsigned)lay_frames[0]);
    // v0.15: SAMPLE RATE turned the other way; OUTPUT; the loop end's zoom shows the join
    CHECK(lay_st[0] == (u32)rate_st(params[0][P_RATE]) && rate_st(95) == 34 && rate_st(99) == 30 && rate_st(30) == 99, "v0.15 SAMPLE RATE: the last drop at value %d = %u us; 95 = 34 us, 99 = 30 us (33.3 kHz), 30 = 99 us", params[0][P_RATE], (unsigned)lay_st[0]);
    { loop_view = VIEW_NONE; out_edit = 0; mores[0][M_OUT] = 0; double pk0, pk6, pk24; params[0][P_MIX] = 50; params[0][P_FREQ] = 99;
      const double r0 = render_note(0, 40, &pk0);
      CHECK(turn(3, 1024) == 0, "v0.17: on LAYER MIX the red knob is the unit's");
      CHECK(key(CLICK_RED, OP1F_DOWN) == 1 && out_edit && loop_view == VIEW_NONE, "v0.17: a red click on the main view: the red knob sets OUTPUT"); key(CLICK_RED, OP1F_UP);
      CHECK(turn(3, 6 * 1024) == 1, "the red turn is taken"); frame();
      const double r6 = render_note(0, 40, &pk6);
      CHECK(mores[0][M_OUT] == 6 && fabs(20 * log10(r6 / r0) - 6) < 0.1, "OUTPUT +6 dB: %d, the level %+.2f dB", mores[0][M_OUT], 20 * log10(r6 / r0));
      frame(); ppm("page_output.ppm");
      turn(3, 40 * 1024); frame();
      const double r24 = render_note(0, 40, &pk24);
      CHECK(mores[0][M_OUT] == 24 && pk24 <= 1.0 && r24 > r6, "OUTPUT held at +24 dB; the output held at full scale (peak %.3f, rms %+.1f dB)", pk24, 20 * log10(r24 / r0));
      mores[0][M_OUT] = 0;
      CHECK(key(CLICK_RED, OP1F_DOWN) == 1 && !out_edit, "v0.17: a red click again: LAYER MIX"); key(CLICK_RED, OP1F_UP);
      CHECK(turn(3, 1024) == 0, "the red knob is the unit's again"); mores[0][M_OUT] = 0; }
    {   // the loop end zoomed: the column left of the middle shows the frame before the loop end, the middle the loop start
      mores[0][mi(0, F_LOOP)] = 1; mores[0][mi(0, F_LSTART)] = 1; mores[0][mi(0, F_LSTART) + 1] = 0; mores[0][mi(0, F_LEND)] = 3; mores[0][mi(0, F_LEND) + 1] = 100;
      key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1); key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1);
      CHECK(loop_view == VIEW_LOOP, "LOOP");
      turn(1, 1024, 1); frame(1);
      const int le = 3 * 256 + 101, ls = 256;
      CHECK(lay_frames[0] > 4u * 256u && mores[0][mi(0, F_LEND) + 1] == 101, "shift + ochre: loop end 1 a frame on (%d; layer %u frames)", mores[0][mi(0, F_LEND) + 1], (unsigned)lay_frames[0]);
      int red = 0, redx = -1; for (int x = WAVE_X; x < WAVE_X + WAVE_W; ++x) if (fb[WAVE1_Y + 1][x] == (unsigned short)KNOB_COLOUR[3]) { ++red; redx = x; }
      CHECK(red == 1 && redx == WAVE_X + WAVE_W / 2 - 1, "the loop end's point at the join, left of the middle (column %d)", redx - WAVE_X);
      ppm("page_loop_join.ppm"); (void)le; (void)ls;
      key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1); }
    {   // v0.17: AUTO PAN (INPUT view, grey knob): each note the next of 8 places; 0: both sides as before (to the bit)
      loop_view = VIEW_NONE; mores[0][M_OUT] = 0; mores[0][M_PAN] = 0; out_edit = 1; params[0][P_MIX] = 50; params[0][P_FREQ] = 99;
      CHECK(key(CLICK_BLUE, OP1F_DOWN_SHIFT, 1) == 1 && loop_view == VIEW_INPUT, "shift + blue click opens INPUT"); key(CLICK_BLUE, OP1F_UP);
      CHECK(turn(2, 1024) == 1, "v0.17: INPUT takes grey (AUTO PAN)"); frame();
      CHECK(mores[0][M_PAN] == 1, "AUTO PAN 1 after a detent"); turn(2, 3 * 1024); frame();
      CHECK(mores[0][M_PAN] == 16, "fast turn: 5 a detent (%d)", mores[0][M_PAN]); turn(2, 30 * 1024); frame();
      CHECK(mores[0][M_PAN] == 100, "held at 100 (%d)", mores[0][M_PAN]); ppm("page_input_pan.ppm"); turn(2, -200 * 1024); frame();
      CHECK(mores[0][M_PAN] == 0, "held at 0 (off)"); frame(); ppm("page_input_off.ppm");
      key(CLICK_BLUE, OP1F_DOWN); key(CLICK_BLUE, OP1F_UP);
      // renders: AUTO PAN 0 against no AUTO PAN value at all (an older sound): the same to the bit
      static IlVoice va, vb; static int oa[256], ob[256];
      auto blk = [&](IlVoice* v, int* o, unsigned cnt, unsigned ev) { Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.rate = 88200; b.block.out = o;
          b.block.values = params[0]; b.block.step = 21426141u; b.block.state = v; b.more = mores[0]; b.more_count = cnt; b.block.events = ev; illusions_render(&b.block); };
      int same = 1;
      for (int db : {0, 6}) { mores[0][M_OUT] = db; pan_next[0] = 0;
        for (int n = 0; n < 60; ++n) { const unsigned ev = n == 0 ? OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS : 0; blk(&va, oa, 32, ev); blk(&vb, ob, 31, ev); if (memcmp(oa, ob, sizeof oa)) same = 0; } }
      CHECK(same, "AUTO PAN 0: the output the same to the bit as a sound without AUTO PAN (OUTPUT 0 and +6 dB)");
      // AUTO PAN 100: notes take places 0, 1, 2 ... 7, 0; the left / right ratio as the plugin's table
      static const int L14[8] = {15601, 10690, 19584, 22021, 12384, 20557, 17131, 7207}, R14[8] = {17131, 20557, 12384, 7207, 19584, 10690, 15601, 22021};
      mores[0][M_OUT] = 0; mores[0][M_PAN] = 100; pan_next[0] = 0; int okp = 1; double worst = 0;
      for (int note = 0; note < 9; ++note) {
        double el = 0, er = 0, em = 0;
        for (int n = 0; n < 30; ++n) { const unsigned ev = n == 0 ? OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS : 0; mores[0][M_PAN] = 100; blk(&va, oa, 32, ev);
          mores[0][M_PAN] = 0; blk(&vb, ob, 32, ev); if (n == 0) { pan_next[0] = (pan_next[0] + 7u) & 7u; for (int i = 0; i < 8; ++i) place_owner[0][i] = 0; }   // vb's note took a place too: give it back
          for (int k = 0; k < 256; k += 2) { el += (double)oa[k] * oa[k]; er += (double)oa[k + 1] * oa[k + 1]; em += (double)ob[k] * ob[k]; } }
        const int pl = note & 7; const double gl = sqrt(el / em), gr = sqrt(er / em);
        const double d = fmax(fabs(20 * log10(gl / (L14[pl] / 16384.0))), fabs(20 * log10(gr / (R14[pl] / 16384.0))));
        if (va.pan[0] != (unsigned)pl || d > 0.05) okp = 0;
        if (d > worst) worst = d; }
      CHECK(okp, "AUTO PAN 100: 9 notes on places 0..7, 0; each side within %.3f dB of the plugin's gains", worst);
      // AUTO PAN 50 halfway (from 1 to the place's gain); OUTPUT +24 dB with AUTO PAN 100: held at full scale
      mores[0][M_PAN] = 50; pan_next[0] = 3; { double el = 0, er = 0, em = 0;
        for (int n = 0; n < 30; ++n) { const unsigned ev = n == 0 ? OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS : 0; mores[0][M_PAN] = 50; blk(&va, oa, 32, ev); mores[0][M_PAN] = 0; blk(&vb, ob, 32, ev);
          for (int k = 0; k < 256; k += 2) { el += (double)oa[k] * oa[k]; er += (double)oa[k + 1] * oa[k + 1]; em += (double)ob[k] * ob[k]; } }
        const double gl = sqrt(el / em), gr = sqrt(er / em), wl = 1 + 0.5 * (L14[3] / 16384.0 - 1), wr = 1 + 0.5 * (R14[3] / 16384.0 - 1);
        CHECK(fabs(20 * log10(gl / wl)) < 0.05 && fabs(20 * log10(gr / wr)) < 0.05, "AUTO PAN 50, place 3: left %+.2f dB, right %+.2f dB (halfway: %+.2f / %+.2f)", 20 * log10(gl), 20 * log10(gr), 20 * log10(wl), 20 * log10(wr)); }
      mores[0][M_OUT] = 24; mores[0][M_PAN] = 100; pan_next[0] = 3; { int pk = 0, sat = 1;
        for (int n = 0; n < 40; ++n) { blk(&va, oa, 32, n == 0 ? OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS : 0); for (int k = 0; k < 256; ++k) { const int a = oa[k] < 0 ? -oa[k] : oa[k]; if (a > pk) pk = a; } }
        sat = pk > 2000000000; CHECK(sat, "OUTPUT +24 dB with AUTO PAN 100 (left +2.6 dB): held at full scale, no wrap (peak %d)", pk); }
      {   // a chord held (3 voices sounding on places 0, 1, 2), one more voice playing note after note: places 3..7, then 3
          // again (0, 1, 2 still sounding are skipped); once the chord has gone to rest, 0 again
          mores[0][M_OUT] = 0; mores[0][M_PAN] = 100; pan_next[0] = 0; for (int i = 0; i < 8; ++i) place_owner[0][i] = 0;
          static IlVoice ch[3], d; static int o2[256];
          for (int i = 0; i < 3; ++i) blk(&ch[i], o2, 32, OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS);
          int seq[7]; for (int i = 0; i < 7; ++i) { blk(&d, o2, 32, (i == 0 ? OP1F_VOICE_FRESH : 0) | OP1F_VOICE_BEGINS); seq[i] = (int)d.pan[0]; }
          CHECK(ch[0].pan[0] == 0 && ch[1].pan[0] == 1 && ch[2].pan[0] == 2 && seq[0] == 3 && seq[4] == 7 && seq[5] == 3 && seq[6] == 4,
                "chord on 0 1 2; the next notes %d %d %d %d %d %d %d (0..2 skipped while they sound)", seq[0], seq[1], seq[2], seq[3], seq[4], seq[5], seq[6]);
          for (int i = 0; i < 3; ++i) ch[i].sounding = 0;
          pan_next[0] = 7; blk(&d, o2, 32, OP1F_VOICE_BEGINS); const int a7 = (int)d.pan[0]; blk(&d, o2, 32, OP1F_VOICE_BEGINS);
          CHECK(a7 == 7 && d.pan[0] == 0, "the chord at rest: its places free again (7 then %u)", d.pan[0]); }
      mores[0][M_OUT] = 0; mores[0][M_PAN] = 0; }
    {   // v0.18: oscillator 2 modulating oscillator 1 (INPUT: red the amount, shift + red click the type)
      loop_view = VIEW_NONE; mores[0][M_OUT] = 0; mores[0][M_PAN] = 0; mores[0][M_MOD] = 0; mores[0][M_MODT] = 0; params[0][P_MIX] = 50; params[0][P_FREQ] = 99;
      key(CLICK_BLUE, OP1F_DOWN_SHIFT, 1); key(CLICK_BLUE, OP1F_UP, 1);
      CHECK(turn(3, 1024) == 1, "v0.18: INPUT takes red (the modulation)"); frame();
      CHECK(mores[0][M_MOD] == 1, "the amount 1 after a detent"); turn(3, -1024); frame();
      int types[5]; for (int i = 0; i < 5; ++i) { types[i] = mores[0][M_MODT]; key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1); frame(); }
      CHECK(loop_view == VIEW_INPUT && types[0] == 0 && types[1] == 1 && types[2] == 2 && types[3] == 3 && types[4] == 0, "shift + red click in INPUT: the type ring, fm, am, sync, ring (%d %d %d %d %d); INPUT stays up", types[0], types[1], types[2], types[3], types[4]);
      mores[0][M_MOD] = 40; mores[0][M_MODT] = 1; frame(); ppm("page_input_mod.ppm"); mores[0][M_MOD] = 0;
      key(CLICK_BLUE, OP1F_DOWN); key(CLICK_BLUE, OP1F_UP);
      static IlVoice va, vb; static int oa[256], ob[256];
      auto blk = [&](IlVoice* v, int* o, unsigned cnt, unsigned ev) { Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.rate = 88200; b.block.out = o;
          b.block.values = params[0]; b.block.step = 21426141u; b.block.state = v; b.more = mores[0]; b.more_count = cnt; b.block.events = ev; illusions_render(&b.block); };
      int same = 1;
      for (int ty = 0; ty < 4; ++ty) { mores[0][M_MODT] = ty; for (int n = 0; n < 40; ++n) { const unsigned ev = n == 0 ? OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS : 0; blk(&va, oa, 34, ev); blk(&vb, ob, 32, ev); if (memcmp(oa, ob, sizeof oa)) same = 0; } }
      CHECK(same, "amount 0, every type: the output the same to the bit as a sound without the modulation's values");
      auto energy = [&](int ty, int amt, int mix, double* e) { mores[0][M_MODT] = ty; mores[0][M_MOD] = amt; params[0][P_MIX] = mix; double s2 = 0;
          for (int n = 0; n < 60; ++n) { blk(&va, oa, 34, n == 0 ? OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS : 0); if (n >= 10) for (int k = 0; k < 256; k += 2) s2 += (double)oa[k] * oa[k]; }
          *e = sqrt(s2 / (50 * 128.0)) / 2147483648.0; };
      double e0, er, ef, ea, es, ea2, e2;
      energy(0, 0, 50, &e0); energy(0, 100, 50, &er); energy(1, 100, 50, &ef); energy(2, 100, 50, &ea); energy(3, 100, 50, &es);
      energy(2, 100, 100, &ea2); energy(2, 0, 100, &e2);
      CHECK(er != e0 && ef != e0 && ea != e0 && es != e0, "amount 100: each type changes the sound (rms off %.4f, ring %.4f, fm %.4f, am %.4f, sync %.4f)", e0, er, ef, ea, es);
      CHECK(e2 > 0.003 && ea2 < e2 * 0.05, "am 100 with LAYER MIX 100 (osc 2 alone): osc 2 silent as the DOC's AM mode (rms %.5f, %.4f without)", ea2, e2);
      {   // FM: osc 1 moves on unevenly (its step changes frame by frame); SYNC: osc 1 restarted when osc 2's loop wraps
          mores[0][M_MODT] = 1; mores[0][M_MOD] = 100; params[0][P_MIX] = 50; blk(&va, oa, 34, OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS); const unsigned f0 = va.idx[0];
          mores[0][M_MOD] = 0; blk(&vb, ob, 34, OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS);
          CHECK(f0 != vb.idx[0], "fm 100: osc 1 at frame %u after a block (%u without)", f0, vb.idx[0]);
          mores[0][mi(1, F_LOOP)] = 1; mores[0][mi(1, F_LSTART)] = 0; mores[0][mi(1, F_LSTART) + 1] = 0; mores[0][mi(1, F_LEND)] = 0; mores[0][mi(1, F_LEND) + 1] = 99;   // osc 2: a 100-frame loop
          mores[0][M_MODT] = 3; mores[0][M_MOD] = 50; unsigned most = 0;
          for (int n = 0; n < 60; ++n) { blk(&va, oa, 34, n == 0 ? OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS : 0); if (va.idx[0] > most) most = va.idx[0]; }
          mores[0][M_MOD] = 0; unsigned free_run = 0; for (int n = 0; n < 60; ++n) { blk(&vb, ob, 34, n == 0 ? OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS : 0); free_run = vb.idx[0]; }
          CHECK(most < 200 && free_run > 3 * most, "sync 50: osc 1 restarted at each wrap of osc 2's 100-frame loop (osc 1 never past frame %u; %u running free)", most, free_run);
          mores[0][mi(1, F_LOOP)] = 0; }
      {   // the extremes: every type at 100 with VOLUME +24 dB on both layers and RESO 40, under the overflow sanitizer: no wrap
          const int k0 = mores[0][vi(0, V_VOL)], k1 = mores[0][vi(1, V_VOL)]; mores[0][vi(0, V_VOL)] = mores[0][vi(1, V_VOL)] = 73; params[0][P_RESO] = 40; int ok = 1;
          for (int ty = 0; ty < 4; ++ty) { double e; energy(ty, 100, 50, &e); if (!(e > 0 && e < 1.5)) ok = 0; }
          mores[0][vi(0, V_VOL)] = k0; mores[0][vi(1, V_VOL)] = k1; params[0][P_RESO] = 0;
          CHECK(ok, "every type at 100, both layers +24 dB, RESO 40: a sound, no wrap"); }
      mores[0][M_MOD] = 0; mores[0][M_MODT] = 0; params[0][P_MIX] = 50; }
    {   // v0.19: the building moves only while the shown sound plays (render's count of sounding blocks moving)
        Op1fFrame f = {}; f.bytes = 40; f.ms = 1000; skin_step(&f, 0); const u32 f0 = sk.f;
        for (u32 i = 1; i <= 50; ++i) { f.ms = 1000 + i * 17u; skin_step(&f, 0); }
        const u32 still = sk.f;
        for (u32 i = 51; i <= 100; ++i) { f.ms = 1000 + i * 17u; skin_sounding[0] = skin_sounding[0] + 3u; skin_step(&f, 0); }
        const u32 moved = sk.f;
        for (u32 i = 101; i <= 150; ++i) { f.ms = 1000 + i * 17u; skin_step(&f, 0); }
        CHECK(still == f0 && moved != still && sk.f == moved, "the building still while silent (step %u -> %u), moving while a voice sounds (-> %u), still again after (%u)", f0, still, moved, sk.f);
    }
    printf("%s (%d failed)\n", fails ? "FAILED" : "all passed", fails);
    return fails != 0;
}
