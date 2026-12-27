// glue_test.cpp (v0.33: the new menus, rework 4: MAIN / SAMPLING / EDIT WS / EDIT MAP, red click the drop layer on every page;
// v0.30: VEL L D M, DROP 6x9 checks at the end): runs illusions.cpp's card functions on a computer with stand-ins for the base (computer only).
// Not a proof that the pack works on the unit (only the unit can say that); it checks the pack's own logic: the drop
// of a clip into layer 1 and layer 2 (the grey click picks the layer), the import over frames, the layer's file and
// its id kept as a more value, a reload from the file after a "restart", layer 2's "auto", the LOOP and EDIT views,
// DRIVE (shift + blue click), the drop watchdogs (a Drop never let go, a drop the unit never finishes), render's
// silence before a note and its sound after, and the page (written as page_*.ppm). v0.3.
// v0.4: the shift page (VOLUME, TUNE slow and fast, PLAY MODE of the drop layer; shift + blue stays the unit's), erase
// (shift + grey click twice; once, or twice too far apart, erases nothing), BWD and TRIG through the card's render, the
// wave outside start..end drawn in grey.
// v0.9: shift + red switches LOOP / EDIT; the wave at the layer's VOLUME (amber past full scale).
// v0.20: the factory presets (given, a late load met, held, the code back to 0, layers from the pack, a sound of its own
// left alone, codes under 32001 untouched).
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
// v0.53: the unit's own disk for il2_guard.h: presets (.json, their engine as text) and their .raw markers
static std::map<std::string, std::string> unit_fs;
static int gd_host_size(const char* p) { auto i = unit_fs.find(p); return i == unit_fs.end() ? -1 : (int)i->second.size(); }
static int gd_host_open(const char* p, const char* m) { if (strcmp(m, "w+b")) return -1; unit_fs[p] = ""; return 3; }
static void gd_host_close(int) {}

// ---- stand-ins for the base
static int params[8][8], mores[8][MORES];   // v0.21: 41
static int heard_shift;                                   // v0.10: what an LFO adds to the values render hears
static std::map<std::string, std::vector<unsigned char>> files;   // v0.40: keyed "<folder>/<name>"
static std::string fk(unsigned folder, const char* name) { return std::to_string(folder) + "/" + name; }
static bool has_file(const std::string& name) { for (unsigned f = 0; f < 8; ++f) if (files.count(fk(f, name.c_str()))) return true; return false; }
static std::string where_file(const std::string& name) { for (unsigned f = 0; f < 8; ++f) if (files.count(fk(f, name.c_str()))) return fk(f, name.c_str()); return ""; }
static int list_fails, remove_count;
static unsigned test_screen = 77, test_disk;          // v0.40
static std::vector<short> buf[8]; static unsigned buf_stereo[8], buf_dropped[8], buf_done[8];
static std::vector<short> lifted; static unsigned lifted_stereo;
static int pending_ticket = 0, ticket_next = 1, pending_slot = -1, frames_until = 0, unit_stalls = 0;
static std::vector<unsigned char> memory_block(16 * 401408 + 32768 + 215040 + 64);
static unsigned riding = 0;
static unsigned short fb[224][480];
static int read_budget;
extern "C" {
const Op1fCard op1f_card_illusions = {};
const unsigned op1f_sample_1 = 1, op1f_more_1 = 1, op1f_read_part_1 = 1;
static std::string log_text;                              // v0.41: every log line kept, for the checks
void op1f_log(int, const char*, int, const char* f, ...) { char t[1024]; va_list a; va_start(a, f); vsnprintf(t, sizeof t, f, a); va_end(a); printf("  log: %s\n", t); log_text += t; log_text += "\n"; }
void* op1f_memory(const Op1fCard*, unsigned ask) { return ask == 1 ? (void*)(((size_t)memory_block.data() + 31) & ~(size_t)31) : 0; }
int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
unsigned op1f_riding(const Op1fCard*, unsigned) { return riding; }
int op1f_param_get(const Op1fCard*, unsigned, unsigned p, unsigned i, int* o) { if (p > 7 || i > 7) return OP1F_BAD_NAME; *o = params[p][i]; return 0; }
int op1f_param_heard(const Op1fCard* c, unsigned a, unsigned p, unsigned i, int* o) { const int r = op1f_param_get(c, a, p, i, o); *o += heard_shift; return r; }
int op1f_param_set(const Op1fCard*, unsigned, unsigned p, unsigned i, int v) { params[p][i] = v; return 0; }
int op1f_more_get(const Op1fCard*, unsigned, unsigned p, unsigned i, int* o) { if (p > 7 || i >= (unsigned)MORES) return OP1F_BAD_NAME; *o = mores[p][i]; return 0; }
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
int op1f_write(const Op1fCard*, unsigned f, const char* name, const void* d, unsigned n) { files[fk(f, name)].assign((const unsigned char*)d, (const unsigned char*)d + n); return (int)n; }
int op1f_remove(const Op1fCard*, unsigned f, const char* name) { ++remove_count; return files.erase(fk(f, name)) ? 0 : OP1F_NO_FILE; }   // v0.40
int op1f_list(const Op1fCard*, unsigned f, char* names, unsigned room) {   // v0.40: the folder's names, each with its zero
    if (list_fails) return OP1F_NOT_NOW;
    const std::string pre = std::to_string(f) + "/"; unsigned at = 0; int n = 0;
    for (auto& kv : files) if (kv.first.compare(0, pre.size(), pre) == 0) { const std::string nm = kv.first.substr(pre.size()); if (at + nm.size() + 1 > room) break; memcpy(names + at, nm.c_str(), nm.size() + 1); at += (unsigned)nm.size() + 1; ++n; }
    return n;
}
static int probe_taken; static std::vector<std::string> probe_names;   // v0.37: names the test says are taken
int op1f_read(const Op1fCard*, unsigned f, const char* name, void* out, unsigned room) {   // v0.37
    if (probe_taken > 0) { --probe_taken; probe_names.push_back(name); return OP1F_TOO_LARGE; }
    auto it = files.find(fk(f, name)); if (it == files.end()) return OP1F_NO_FILE;
    if (it->second.size() > room) return OP1F_TOO_LARGE;
    memcpy(out, it->second.data(), it->second.size()); return (int)it->second.size();
}
int op1f_read_part(const Op1fCard*, unsigned f, const char* name, unsigned off, void* out, unsigned n) {
    auto it = files.find(fk(f, name)); if (it == files.end()) return OP1F_NO_FILE;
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
    f.screen = test_screen; f.disk = test_disk;        // v0.40: the sound list (45) and disk mode for files_test
    illusions_frame(&f);
}
static int key(unsigned k, unsigned what, int shift = 0) { Op1fInput e = {}; e.bytes = 40; e.what = what; e.key = k; e.mine = 1; e.shift = (unsigned)shift; e.thread = OP1F_KEY_THREAD; return illusions_input(&e); }
static int click(unsigned k, int shift = 0) { const int r = key(k, shift ? OP1F_DOWN_SHIFT : OP1F_DOWN, shift); key(k, OP1F_UP, shift); return r; }   // v0.33
static int turn(unsigned knob, int t, int shift = 0) { Op1fInput e = {}; e.bytes = 40; e.what = OP1F_TURN; e.key = knob; e.turn = t; e.mine = 1; e.shift = (unsigned)shift; e.thread = OP1F_KEY_THREAD; return illusions_input(&e); }
static void ppm(const char* name) {
    FILE* f = fopen(name, "wb"); fprintf(f, "P6 480 224 255\n");
    for (int y = 0; y < 224; ++y) for (int x = 0; x < 480; ++x) { unsigned p = fb[y][x]; unsigned char c[3] = {(unsigned char)((p >> 11) << 3), (unsigned char)(((p >> 5) & 63) << 2), (unsigned char)((p & 31) << 3)}; fwrite(c, 1, 3, f); }
    fclose(f);
}
static double render_sig;              // v0.34: a signature of the last render_note's output (two renders told apart)
static double render_note(unsigned slot, int frames_out, double* peak) {
    static IlVoice v; static int out[256]; Op1fVoiceBlockMore b = {}; render_sig = 0;
    b.block.bytes = 60; b.block.slot = slot; b.block.frames = 128; b.block.rate = 88200; b.block.out = out; b.block.values = params[slot];
    b.block.step = 21426141u / 2 * 2; b.block.state = &v; b.more = mores[slot]; b.more_count = MORES;   // v0.15: OUTPUT, v0.17: AUTO PAN, v0.18: the modulation
    double e = 0; *peak = 0;
    for (int n = 0; n < frames_out; ++n) {
        b.block.events = n == 0 ? (OP1F_VOICE_FRESH) : (n == 2 ? OP1F_VOICE_BEGINS : 0);
        illusions_render(&b.block);
        for (int i = 0; i < 256; ++i) { const double s = out[i] / 2147483648.0; e += s * s; render_sig += s * (n * 256 + i + 1); if (fabs(s) > *peak) *peak = fabs(s); if (n < 2 && out[i]) return -1; }
    }
    return sqrt(e / (frames_out * 256.0));
}
static int fails = 0;
#define CHECK(c, ...) do { if (c) printf("ok    "); else { printf("FAIL  "); ++fails; } printf(__VA_ARGS__); printf("\n"); } while (0)

int main() {
    // the sounds: slot 0 rides illusions with the recipe's starts; slot 3 holds a stereo clip of the unit's
    const int starts[8] = {80, 0, 7, 50, 129 - 34 /* v0.15: SAMPLE RATE 95 = 34 us */, 0, 0, 0}, mstarts[28] = {0, 0, 0, 4095, 255, 0, 0, 4095, 255, 0, 0, 0, 0, 4095, 255, 0, 0, 4095, 255, 0, 0, 49, 0, 0, 49, 0, 0, 0};   // v0.33g: DRIVE 0 (on LINE)
    for (int s = 0; s < 8; ++s) { for (int i = 0; i < 8; ++i) params[s][i] = starts[i]; for (int i = 0; i < 28; ++i) mores[s][i] = mstarts[i]; mores[s][M_PATH] = IL_MORE_START[M_PATH]; }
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
    char name[16]; ill_name(name, (u32)mores[0][M_ID1]);
    CHECK(files.count(fk(FOLDER_TEMP, name)) && files[fk(FOLDER_TEMP, name)].size() == wav_bytes(lay_frames[0]) && mores[0][M_KIND1] == 1 && temps_has((u32)mores[0][M_ID1]),
          "v0.40: its file illusionstemp/%s is a WAV of the codes (%u bytes), kind 1, temporary", name, (unsigned)files[fk(FOLDER_TEMP, name)].size());
    { u32 fr = 0, st = 0; CHECK(wav_parse(files[fk(FOLDER_TEMP, name)].data(), (u32)files[fk(FOLDER_TEMP, name)].size(), &fr, &st) && fr == lay_frames[0] && st == 34
          && memcmp(files[fk(FOLDER_TEMP, name)].data() + HEAD, region(0, 0) + HEAD, fr) == 0, "v0.40: the WAV reads back: %u frames at %u us, the region's codes", fr, st); }
    CHECK(quiet[0] == 0, "the sound plays again");
    {   // v0.37 (Krikor's report): a drop never writes over a file the folder has; a sound loaded during the import is left alone
        const int id_a = mores[0][M_ID1]; const std::vector<unsigned char> keep_a = files[fk(FOLDER_TEMP, name)];
        probe_taken = 3; probe_names.clear();             // the first three names looked at are taken (as the old sounds' files)
        key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP);
        int n2 = 0; while ((job.kind != JOB_NONE || drop_ticket) && n2 < 2000) { frame(); ++n2; }
        char nn[16]; ill_name(nn, (u32)mores[0][M_ID1]); bool none_written = true;
        for (const std::string& t : probe_names) if (has_file(t) || t == nn) none_written = false;
        CHECK(probe_names.size() == 3 && none_written && mores[0][M_ID1] != id_a && has_file(nn) && files[fk(FOLDER_TEMP, name)] == keep_a,
              "v0.37: the first 3 names looked at are taken (%s ...): none written, the drop takes another (%s); the older file %s untouched", probe_names.empty() ? "" : probe_names[0].c_str(), nn, name);
        // a sound loaded onto the slot during the import (its ids change): the drop kept as a new file, the sound not changed
        std::vector<unsigned char> f2(16 + 500, 128); for (int i = 0; i < 16; ++i) f2[i] = 0; f2[0] = 'I'; f2[1] = 'L'; f2[2] = 'M'; f2[3] = '1'; f2[4] = 0xf4; f2[5] = 1; f2[9] = 34;
        files[fk(0, "1234.ilm")] = f2;
        const size_t nfiles = files.size();
        key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP);
        int n3 = 0; bool swapped = false;
        while ((job.kind != JOB_NONE || drop_ticket) && n3 < 2000) { frame(); ++n3; if (!swapped && job.kind == JOB_FEED) { mores[0][M_ID1] = 0x1234; mores[0][M_KIND1] = 0; mores[0][M_ID2] = 0; swapped = true; } }
        for (int i = 0; i < 200 && lay_frames[0] != 500; ++i) frame();
        CHECK(swapped && mores[0][M_ID1] == 0x1234 && mores[0][M_ID2] == 0 && files.size() == nfiles + 1 && lay_frames[0] == 500,
              "v0.37: another sound loaded during the import: its ids untouched, the drop kept as a new file, the region holds the loaded sound's layer (%u frames)", (unsigned)lay_frames[0]);
        mores[0][M_ID1] = id_a; mores[0][M_KIND1] = 1; mores[0][M_ID2] = 0; for (int i = 0; i < 30; ++i) frame();   // back to the first drop's layer, as below expects
        CHECK(lay_frames[0] == 29412 || lay_frames[0] == 29413, "v0.37: the first drop's layer back (%u frames)", (unsigned)lay_frames[0]);
    }
    frame(); ppm("page_layer1.ppm");
    double r = render_note(0, 100, &pk); CHECK(r > 0.01, "a note sounds: rms %.3f, peak %.3f (layer 2 at auto doubles layer 1)", r, pk);
    // a red click (v0.33; was grey): the next Drop goes into layer 2, at another rate (shift on Drop no longer matters)
    CHECK(key(CLICK_RED, OP1F_DOWN) == 1 && drop_target == 1 && loop_view == VIEW_NONE, "v0.33: a red click makes layer 2 the drop layer, MAIN stays"); key(CLICK_RED, OP1F_UP);
    frame(); ppm("page_target2.ppm");
    params[0][P_RATE] = 129 - 60;                       // v0.15: the value turned the other way: 69 = 60 us
    key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP);
    n = 0; while ((job.kind != JOB_NONE || drop_ticket) && n < 2000) { frame(); ++n; }
    CHECK(lay_frames[1] > 0 && lay_st[1] == 60 && mores[0][M_ID2] != 0, "layer 2 imported at 60 us: %u frames", (unsigned)lay_frames[1]);
    CHECK(lay_st[0] == 34, "layer 1 keeps its own rate");
    CHECK(key(CLICK_RED, OP1F_DOWN) == 1 && drop_target == 0, "v0.33: another red click: layer 1 again"); key(CLICK_RED, OP1F_UP);
    CHECK(turn(3, 1024) == 0 && key(CLICK_GREY, OP1F_DOWN) == 0, "v0.33: on MAIN the red knob is the unit's (LAYER MIX), a grey click too");
    // the restart: everything of the pack's memory forgotten, the sound's values kept: both layers back from their files
    for (int i = 0; i < 16; ++i) { lay_frames[i] = 0; have[i].valid = 0; }
    memset(memory_block.data(), 0, memory_block.size());
    n = 0; do { frame(); ++n; } while ((job.kind != JOB_NONE || lay_frames[0] == 0 || lay_frames[1] == 0) && n < 200);
    CHECK(lay_frames[0] > 0 && lay_frames[1] > 0 && lay_st[0] == 34 && lay_st[1] == 60, "after a restart both layers read back from their files in %d frames", n);
    // v0.33 EDIT (shift + ochre click, the drop layer): its loop points, coarse (pages) and fine (frames, shift), zoom
    CHECK(click(CLICK_OCHRE, 1) == 1 && loop_view == VIEW_EDIT, "v0.33: shift + ochre click opens EDIT WS on its first page, EDIT");
    turn(2, 3 * 1024); turn(3, -1024); frame();
    {   // v0.25: a page step lands on the nearest peak / trough within half a page
        const u8* d = region(0, 0) + HEAD; const u32 n = lay_frames[0];
        const u32 s1 = snap_turn(d, 1, n, 48u * 256u), e1 = snap_turn(d, 1, n, n - 1u - 256u);
        const u32 ls1 = pos_of(mores[0], 0, F_LSTART), le1 = pos_of(mores[0], 0, F_LEND);
        auto turns_at = [&](u32 k) {                         // k inside a run of equal codes higher (or lower) than both its neighbours
            u32 i = k, j = k; while (i > 0 && d[i - 1] == d[k]) --i; while (j + 1 < n && d[j + 1] == d[k]) ++j;
            return i > 0 && j + 1 < n && ((d[i - 1] < d[k] && d[j + 1] < d[k]) || (d[i - 1] > d[k] && d[j + 1] > d[k])); };
        CHECK(ls1 == s1 && le1 == e1 && (ls1 > 48u * 256u ? ls1 - 48u * 256u : 48u * 256u - ls1) <= 128u && turns_at(ls1) && (turns_at(le1) || le1 == n - 1u - 256u),
              "EDIT turns: grey loop start 1 near page 48 (3 detents at once: x16), snapped to %u (a %s); loop end 1 one page under the last frame: %u (%d from the page; 0: no turn of the wave within half a page there)",
              ls1, d[ls1] > d[ls1 - 1] ? "peak" : "trough", le1, (int)le1 - (int)(n - 1u - 256u));
        // the snap itself: a sine of 112 frames; a run of equal codes; nothing to snap to
        static u8 w[4000]; for (u32 i = 0; i < 4000u; ++i) w[i] = (u8)(128 + (int)(100.0 * sin(2 * M_PI * i / 112.0) + (i < 0 ? 0 : 0.5)) - (sin(2 * M_PI * i / 112.0) < 0 ? 1 : 0));
        const u32 z = snap_turn(w, 1, 4000, 896u);          // a rising zero crossing: the peak (28) or the trough (84) of its cycle
        CHECK(z == 868u || z == 924u, "v0.25 snap: from a zero crossing (896) to the nearest peak / trough %u (868 or 924, a flat top's middle)", z);
        static u8 fl[600]; for (u32 i = 0; i < 600u; ++i) fl[i] = 128;
        CHECK(snap_turn(fl, 1, 600, 300) == 300u, "v0.25 snap: nothing where the wave never turns (silence): the page step stays");
        for (u32 i = 0; i < 600u; ++i) fl[i] = (u8)(i < 280 ? 100 + i / 10 : 128 - (i - 280) / 10);   // a flat top 280..289 at 128? (up then down)
        const u32 q = snap_turn(fl, 1, 600, 400);
        CHECK(fl[q] >= fl[q - 1] && fl[q] >= fl[q + 1] && q >= 270 && q <= 290, "v0.25 snap: a flat top: its middle (%u)", q);
        static u8 st[1200]; for (u32 i = 0; i < 600u; ++i) { st[2 * i] = (u8)(128 + (int)(90.0 * sin(2 * M_PI * i / 112.0))); st[2 * i + 1] = 128; }
        const u32 qs = snap_turn(st, 2, 600, 300);
        CHECK(qs != 300u && ((st[2 * qs] > st[2 * qs - 2] && st[2 * qs] >= st[2 * qs + 2]) || (st[2 * qs] < st[2 * qs - 2] && st[2 * qs] <= st[2 * qs + 2])), "v0.25 snap: a stereo layer read on its left frames (%u)", qs);
    }
    const u32 before_fine = pos_of(mores[0], 0, F_LSTART);
    turn(2, 1024, 1);
    frame(1); ppm("page_loop_zoom.ppm");
    CHECK(pos_of(mores[0], 0, F_LSTART) == before_fine + 1u && zoom_knob == 2, "shift + grey: loop start 1 one frame on (no snap, zoomed): %u", pos_of(mores[0], 0, F_LSTART));
    turn(3, 1024); frame(1);                             // v0.46 (Krikor): a turn without shift is remembered: shift then zooms on that point at once
    CHECK(zoom_knob == 3, "v0.46: red turned without shift in EDIT: shift held zooms on loop end 1 (zoom_knob %u)", zoom_knob);
    { const u32 s0 = pos_of(mores[0], 0, F_START); turn(0, 1024); frame(); turn(0, -1024); frame(1); ppm("page_start_zoom_v046.ppm");
      CHECK(zoom_knob == 0 && pos_of(mores[0], 0, F_START) == s0, "v0.46: blue turned without shift: shift held zooms on start 1 (zoom_knob %u, start back at %u)", zoom_knob, s0); }
    turn(1, 1024); turn(1, -1024); frame(1);
    CHECK(zoom_knob == 1, "v0.46: ochre turned without shift: shift held zooms on end 1 (zoom_knob %u)", zoom_knob);
    click(CLICK_BLUE); frame();
    CHECK(mores[0][mi(0, F_LOOP)] == 1 && mores[0][mi(1, F_LOOP)] == 0, "v0.33: a blue click in EDIT turns the drop layer's loop on (layer 1's; layer 2's untouched)");
    mores[0][mi(0, F_LSTART)] = 10; mores[0][mi(0, F_LSTART) + 1] = 0; mores[0][mi(0, F_LEND)] = 40; mores[0][mi(0, F_LEND) + 1] = 255; frame(); ppm("page_loop.ppm");
    r = render_note(0, 2000, &pk); CHECK(r > 0.005, "a held note keeps sounding on the loop past the sample's end: rms %.4f", r);
    click(CLICK_OCHRE, 1);
    CHECK(!loop_view && turn(0, 1024) == 0, "v0.33: shift + ochre click in EDIT goes back to MAIN; the knobs are the unit's again");
    // EDIT: start 1 moved on, the note starts there; end 2 brought in (a red click makes layer 2 the drop layer: EDIT shows it)
    CHECK(click(CLICK_OCHRE, 1) == 1 && loop_view == VIEW_EDIT, "shift + ochre click opens EDIT again");
    turn(0, 2 * 1024); frame();
    CHECK(click(CLICK_RED) == 1 && drop_target == 1 && loop_view == VIEW_EDIT, "v0.33: a red click in EDIT: layer 2 the drop layer, EDIT stays");
    turn(1, -1024); frame(); click(CLICK_RED); frame();
    CHECK(mores[0][mi(0, F_START)] == 8 && mores[0][mi(1, F_END)] * 256 + mores[0][mi(1, F_END) + 1] == (int)lay_frames[1] - 1 - 256,
          "EDIT turns: start 1 = page %d (2 detents: x4), end 2 one page under layer 2's last frame", mores[0][mi(0, F_START)]);
    { IlLayer L; spans_of(mores[0], 28, 0, lay_frames[0], &L); CHECK(L.play_start == 8 * 256 && L.loop_start == 10 * 256 && L.loop_end == 41 * 256, "layer 1 plays from frame %u, loops %u..%u", L.play_start, L.loop_start, L.loop_end); }
    mores[0][mi(0, F_LOOP)] = 0;
    { static IlVoice v; static int out[256]; Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.out = out; b.block.values = params[0];
      b.block.step = 21426141u; b.block.state = &v; b.more = mores[0]; b.more_count = 30; b.block.events = OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS; illusions_render(&b.block);
      CHECK(v.idx[0] >= 8u * 256u && v.idx[0] < 8u * 256u + 256u, "a note starts at start 1 (oscillator 1 at frame %u after a block)", v.idx[0]); }
    turn(1, -1024, 1);
    frame(1); ppm("page_edit_zoom.ppm"); frame(0); ppm("page_edit.ppm");
    CHECK(click(CLICK_OCHRE) == 1 && loop_view == VIEW_SOUND, "v0.33: an ochre click in EDIT: SOUND");
    CHECK(click(CLICK_GREY) == 0 && click(CLICK_BLUE, 1) == 0 && loop_view == VIEW_SOUND, "v0.33: SOUND: a grey click and shift + blue click are not the page's");
    CHECK(click(CLICK_OCHRE) == 1 && loop_view == VIEW_EDIT, "v0.33: an ochre click in SOUND: back to EDIT");
    CHECK(click(CLICK_GREY) == 0 && loop_view == VIEW_EDIT, "v0.33b: a grey click in EDIT is not the page's (FADE moved to SOUND)");
    click(CLICK_OCHRE); click(CLICK_OCHRE, 1); click(CLICK_OCHRE, 1);
    CHECK(loop_view == VIEW_EDIT, "v0.33: from SOUND, shift + ochre click: MAIN; again: EDIT WS opens on EDIT");
    click(CLICK_OCHRE, 1);
    CHECK(!loop_view, "v0.33: shift + ochre click in EDIT: MAIN");
    frame(1); ppm("page_shift.ppm");
    // v0.33e: no compensation: a quiet clip (-30 dBFS), clean at DRIVE 0 and +8 (LINE), comes in 8 dB hotter.
    { const unsigned char* d = (const unsigned char*)op1f_memory(0, 1) + HEAD;
      params[0][P_RATE] = 129 - 34; lifted.clear(); for (int i = 0; i < 44100; ++i) lifted.push_back((short)(1036 * sin(i * 0.0627) * exp(-i / 20000.0)));
      key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP); { int k = 0; while ((job.kind != JOB_NONE || drop_ticket) && k < 2000) { frame(); ++k; } }
      double e0 = 0; for (unsigned i = 0; i < 4000; ++i) e0 += (d[i] - 128.0) * (d[i] - 128.0);
      CHECK(key(CLICK_OCHRE, OP1F_DOWN) == 0 && loop_view == VIEW_NONE, "an ochre click is the unit's again");
      CHECK(key(CLICK_BLUE, OP1F_DOWN) == 0 && loop_view == VIEW_NONE, "a plain blue click does not open SAMPLING");
      CHECK(click(CLICK_BLUE, 1) == 1 && loop_view == VIEW_SAMPLING, "v0.33: shift + blue click opens SAMPLING");
      CHECK(turn(3, 8 * 1024) == 1, "SAMPLING takes red (DRIVE)"); frame();
      CHECK(turn(1, 1024) == 1, "SAMPLING takes ochre (the stereo cut's channel)"); frame();
      CHECK(mores[0][M_FOLD] == FOLD_L, "stereo cut: l"); frame(); ppm("page_drive.ppm"); turn(1, -1024); frame();
      CHECK(mores[0][M_FOLD] == FOLD_MIX, "stereo cut: l + r again");
      CHECK(mores[0][M_DRIVE] == 8 && mores[0][M_PATH] == IL_PATH_LINE, "v0.33g: a sound starts on LINE at DRIVE 0; 0 + 8 = %+d", mores[0][M_DRIVE]);
      {   // v0.33: SAMPLE RATE on SAMPLING's blue knob, the unit's own value set by the pack (op1f_param_set); the grey knob free
          const int r0 = params[0][P_RATE]; turn(0, 1024); frame(); const int r1 = params[0][P_RATE]; turn(0, -1024); turn(0, 1024, 1); turn(0, -1024, 1); frame();
          turn(0, 200 * 1024); frame(); const int hi = params[0][P_RATE]; turn(0, -200 * 1024); frame(); const int lo = params[0][P_RATE];
          params[0][P_RATE] = r0;
          CHECK(r1 == r0 + 1 && hi == 99 && lo == 30, "v0.33 SAMPLING: SAMPLE RATE +1 a detent (%d -> %d), held at 99 / 30 (%d %d)", r0, r1, hi, lo); }
      {   // v0.33c: the grey knob, the path (v0.33g from line down: line, comp, mic, held); the red knob one DRIVE for all, white under 0, red from 0
          int pth[4]; for (int i = 0; i < 4; ++i) { pth[i] = mores[0][M_PATH]; turn(2, -1024); frame(); }
          const int kept = mores[0][M_DRIVE]; turn(3, 30 * 1024); frame(); const int hi = mores[0][M_DRIVE], chi = val_c[3]; ppm("page_sampling_line.ppm");
          turn(3, -60 * 1024); frame(); const int lo = mores[0][M_DRIVE], clo = val_c[3]; turn(3, 12 * 1024); frame(); const int c0 = val_c[3];
          CHECK(pth[0] == 2 && pth[1] == 1 && pth[2] == 0 && pth[3] == 0 && kept == 8 && hi == 18 && lo == -12 && chi == (int)KNOB_COLOUR[3] && clo == (int)WHITE && c0 == (int)KNOB_COLOUR[3],
                "v0.33c SAMPLING: grey line, comp, mic, held (%d %d %d %d); the path keeps DRIVE; held at +18 (v0.33f) / -12; red from 0, white under 0", pth[0], pth[1], pth[2], pth[3]);
          mores[0][M_DRIVE] = 8; mores[0][M_PATH] = IL_PATH_LINE; frame(); }
      CHECK(click(CLICK_BLUE) == 0 && click(CLICK_OCHRE) == 0 && click(CLICK_GREY, 1) == 0 && loop_view == VIEW_SAMPLING, "v0.33 SAMPLING: blue, ochre, shift + grey clicks are not the page's");
      CHECK(click(CLICK_RED) == 1 && drop_target == 1 && loop_view == VIEW_SAMPLING, "v0.33 SAMPLING: a red click picks the drop layer"); click(CLICK_RED);
      CHECK(click(CLICK_BLUE, 1) == 1 && loop_view == VIEW_NONE, "v0.33: shift + blue click closes SAMPLING");
      lifted.clear(); for (int i = 0; i < 44100; ++i) lifted.push_back((short)(1036 * sin(i * 0.0627) * exp(-i / 20000.0)));
      key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP); int k = 0; while ((job.kind != JOB_NONE || drop_ticket) && k < 2000) { frame(); ++k; }
      double e1 = 0; for (unsigned i = 0; i < 4000; ++i) e1 += (d[i] - 128.0) * (d[i] - 128.0);
      {   const double want = 8.0;                                                                  // v0.33e: 8 dB in, 8 dB out
          CHECK(fabs(10 * log10(e1 / e0) - want) < 0.6, "v0.33: a quiet clip (clean at both) at LINE DRIVE +8 against 0: %+.2f dB (%+.2f dB expected)", 10 * log10(e1 / e0), want); }
      {   // v0.33b: a full-scale clip, every path at its hottest and coolest: never at the codes' rails
          int rails = 0, ok = 1; const int P_[6] = {0, 0, 1, 1, 2, 2}, L_[6] = {-12, 18, -12, 18, -12, 18};   // v0.33f: up to +18
          for (int c = 0; c < 6; ++c) {
              lifted.clear(); for (int i = 0; i < 22050; ++i) lifted.push_back((short)(i < 2000 ? 0 : (i & 64 ? 32767 : -32767) * (i % 7000 < 3500 ? 1 : 0)));   // bursts of a full-scale square
              mores[0][M_PATH] = P_[c]; mores[0][M_DRIVE] = L_[c];
              key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP); int k = 0; while ((job.kind != JOB_NONE || drop_ticket) && k < 2000) { frame(); ++k; }
              int r = 0, pk = 0; for (unsigned i = 0; i < lay_frames[0]; ++i) { r += d[i] <= 1 || d[i] >= 255; const int a = d[i] > 128 ? d[i] - 128 : 128 - d[i]; if (a > pk) pk = a; }
              rails += r; if (pk < 15) ok = 0; }   // v0.33e: -12 is 12 dB under 0 (no compensation)
          mores[0][M_PATH] = IL_PATH_LINE; mores[0][M_DRIVE] = 8;
          CHECK(rails == 0 && ok, "v0.33c: full-scale square bursts through mic / comp / line at DRIVE -12 and +18: no code at the rails (%d), each loud", rails); }
      {   // v0.33e (Krikor): LINE the reference; MIC at its 0 within 1.5 dB of LINE's 0, COMP (v0.33g: +6 dB in, ~+3.5 out) within 1.5 of +3.5; 12 dB of gain from -12 to 0 on the
          // clean side (LINE / MIC within 1 dB); a drum-like clip
          // (decaying hits of noise, one-pole low-passed as a drum's spectrum falls, + a low tone; peak 0 dBFS: white noise loses
          // ~1 dB in the sampling filter); and nothing at the rails at -12 / 0 / +12
          lifted.clear(); unsigned z = 12345u; double ein = 0, lp = 0; int peak = 0; std::vector<double> raw;
          for (int i = 0; i < 44100; ++i) { z = z * 1664525u + 1013904223u; const double e = exp(-(i % 11025) / 1500.0);
              lp += 0.3 * (((int)(z >> 16) - 32768) / 32768.0 - lp);
              raw.push_back(lp * e + 0.3 * sin(i * 0.012) * exp(-(i % 11025) / 3000.0)); }
          double mx = 0; for (double v : raw) mx = fmax(mx, fabs(v));
          for (double v : raw) { const short q = (short)lrint(v / mx * 32767); lifted.push_back(q); ein += (double)q * q; if (abs(q) > peak) peak = abs(q); }
          const double rin = 10 * log10(ein / lifted.size() / (32767.0 * 32767.0));
          double got[3][3]; int rails = 0;
          for (int p = 0; p < 3; ++p) for (int l = 0; l < 3; ++l) {
              mores[0][M_PATH] = p; mores[0][M_DRIVE] = 12 * l - 12;
              key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP); int k = 0; while ((job.kind != JOB_NONE || drop_ticket) && k < 2000) { frame(); ++k; }
              double e = 0; for (unsigned i = 0; i < lay_frames[0]; ++i) { e += (d[i] - 127.5) * (d[i] - 127.5); rails += d[i] <= 1 || d[i] >= 255; }
              got[p][l] = 10 * log10(e / lay_frames[0] / (127.0 * 127.0)) - rin; }
          mores[0][M_PATH] = IL_PATH_LINE; mores[0][M_DRIVE] = 8;
          CHECK(peak == 32767 && fabs(got[0][1] - got[2][1]) < 1.5 && fabs(got[1][1] - got[2][1] - 3.5) < 1.5 && fabs(got[2][1] - got[2][0] - 12) < 1.0 && fabs(got[0][1] - got[0][0] - 12) < 1.0 && rails == 0,
                "v0.33e: DRIVE 0 against the clip (%.1f dBFS rms): line %+.2f, mic %+.2f, comp %+.2f dB; -12 / +12: line %+.1f / %+.1f, mic %+.1f / %+.1f, comp %+.1f / %+.1f; rails %d",
                rin, got[2][1], got[0][1], got[1][1], got[2][0], got[2][2], got[0][0], got[0][2], got[1][0], got[1][2], rails); } }
    // v0.5: a stereo cut comes in as a mono layer: L + R, L or R. The cut: L a sine, R silent; then L silent, R the sine
    { const unsigned char* d = (const unsigned char*)op1f_memory(0, 1) + HEAD;
      double e[3]; const int folds[3] = {FOLD_MIX, FOLD_L, FOLD_R};
      for (int f = 0; f < 3; ++f) {
          // v0.33d: the sine at -18 dBFS (was -30: with the rms compensation at DRIVE +10 that is ~4 codes, the code's floor biased it)
          lifted.clear(); for (int i = 0; i < 22050; ++i) { lifted.push_back((short)(4000 * sin(i * 0.0627))); lifted.push_back(0); }
          lifted_stereo = 1; mores[0][M_FOLD] = folds[f];
          key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP); int k = 0; while ((job.kind != JOB_NONE || drop_ticket) && k < 2000) { frame(); ++k; }
          { double mean = 0; for (unsigned i = 2000; i < 12000; ++i) mean += d[i]; mean /= 10000;   // v0.33d: about the block's mean (the code's floor)
            e[f] = 0; for (unsigned i = 2000; i < 12000; ++i) e[f] += (d[i] - mean) * (d[i] - mean); }
          CHECK(lay_stereo[0] == 0 && lay_frames[0] > 14000 && lay_frames[0] < 15000, "stereo cut, fold %d: layer 1 mono, %u frames (22,050 stereo frames at 34 us)", folds[f], (unsigned)lay_frames[0]);
      }
      CHECK(fabs(10 * log10(e[0] / e[1]) + 6.02) < 0.5 && e[2] < e[1] * 1e-3, "L + R is L at -%.2f dB; R alone (silent here) %.1f dB under L", -10 * log10(e[0] / e[1]), 10 * log10(e[2] / e[1]));
      lifted_stereo = 0; mores[0][M_FOLD] = FOLD_MIX;
      // a stereo layer file of v0.4 loads as mono, (L + R) / 2
      std::vector<unsigned char> f(16 + 2 * 1000); memcpy(f.data(), "ILM1", 4); f[4] = 1000 & 255; f[5] = 1000 >> 8; f[8] = 1; f[9] = 34;
      for (int i = 0; i < 1000; ++i) { f[16 + 2 * i] = 200; f[16 + 2 * i + 1] = 101; }
      files[fk(0, "0abc.ilm")] = f; mores[0][M_KIND2] = 0; mores[0][M_ID2] = 0xabc; int k = 0; do { frame(); ++k; } while ((job.kind != JOB_NONE || lay_frames[1] != 1000) && k < 50);
      const unsigned char* d2 = (const unsigned char*)op1f_memory(0, 1) + 401408 + HEAD;
      CHECK(lay_frames[1] == 1000 && lay_stereo[1] == 0 && d2[0] == 151 && d2[999] == 151, "a stereo file loads as a mono layer: %u frames, code %u (= (200 + 101 + 1) / 2)", (unsigned)lay_frames[1], d2[0]); }
    // v0.33: SOUND (EDIT WS page 2), for the drop layer (layer 1 here): TUNE, VOLUME, PLAY MODE (v0.4-v0.32: MAIN with shift)
    CHECK(drop_target == 0 && turn(0, 1024, 1) == 1, "v0.33: shift + blue on MAIN is the pack's (MOD amount)"); frame();
    CHECK(mores[0][M_MOD] == 1, "v0.33: MOD amount 1"); mores[0][M_MOD] = 0;
    click(CLICK_OCHRE, 1); click(CLICK_OCHRE);
    CHECK(loop_view == VIEW_SOUND && turn(0, 3 * 1024) == 1, "v0.33b: shift + ochre click, ochre click: SOUND takes blue (VOLUME)"); frame();
    CHECK(mores[0][vi(0, V_VOL)] == 52, "v0.33b VOLUME 1 on the blue knob: three detents, +3 dB (value %d)", mores[0][vi(0, V_VOL)]);
    turn(1, 1024); frame(); turn(1, 2 * 1024); frame();
    CHECK(mores[0][vi(0, V_TUNE)] == 300, "v0.11 TUNE 1 on the ochre knob: a semitone a detent: three detents, +3 st (%d)", mores[0][vi(0, V_TUNE)]);
    turn(1, 1024, 1); frame(); turn(1, -3 * 1024, 1); frame(1); ppm("page_tune_fine.ppm");
    CHECK(mores[0][vi(0, V_TUNE)] == 298 && !erase_armed, "v0.33 TUNE 1 with shift: a cent a detent: +1 -3 cents (%d)", mores[0][vi(0, V_TUNE)]);
    turn(1, 1024); frame();
    CHECK(mores[0][vi(0, V_TUNE)] == 398, "v0.33: without shift: semitones again (%d)", mores[0][vi(0, V_TUNE)]);
    CHECK(click(CLICK_OCHRE, 1) == 1 && loop_view == VIEW_NONE, "v0.33: shift + ochre click in SOUND: MAIN");
    { loop_view = VIEW_SAMPLING; params[0][P_RATE] = 50; frame(0); static unsigned short a[224][480]; memcpy(a, fb, sizeof a);
      heard_shift = 9; frame(0); const int same = !memcmp(a, fb, sizeof a); heard_shift = 0; loop_view = VIEW_NONE;
      heard_shift = 9; frame(0); static unsigned short c[224][480]; memcpy(c, fb, sizeof c); heard_shift = 0; frame(0); const int main_moves = memcmp(c, fb, sizeof c) != 0;
      CHECK(same && main_moves, "v0.10 SAMPLE RATE (v0.33: on SAMPLING) drawn as set: the same picture with an LFO's +9 heard; MAIN still shows what is heard"); }
    mores[0][vi(0, V_TUNE)] = 202;
    loop_view = VIEW_SOUND;
    turn(3, 1024); frame();
    CHECK(mores[0][vi(0, V_MODE)] == IL_BWD && mores[0][vi(1, V_MODE)] == IL_FWD, "PLAY MODE 1: one detent, bwd; layer 2's untouched");
    turn(3, 4 * 1024); frame();
    CHECK(mores[0][vi(0, V_MODE)] == 2, "v0.10 PLAY MODE 1: three modes, held at fwdbwd (%d)", mores[0][vi(0, V_MODE)]);
    turn(3, -1024); frame();
    frame(0); ppm("page_sound.ppm"); loop_view = VIEW_NONE;
    { char t[16]; tune_text(t, 202); char u[16]; tune_text(u, -150); char w[16]; vol_text(w, 0); char x2[16]; vol_text(x2, 73);
      CHECK(!strcmp(t, "+2st +2c") && !strcmp(u, "-1st -50c") && !strcmp(w, "-inf") && !strcmp(x2, "+24db"), "the values' texts: %s, %s, %s, %s", t, u, w, x2); }
    CHECK(turn(1, 1024, 0) == 0, "without shift the ochre knob is the unit's (RESO)");
    CHECK(key(CLICK_OCHRE, OP1F_DOWN) == 0, "a plain ochre click on MAIN is still the unit's");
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
      { unsigned char* d = (unsigned char*)op1f_memory(0, 1) + HEAD; for (unsigned i = 0; i < lay_frames[0]; ++i) d[i] = (unsigned char)(128 + 120 * sin(i * 0.05)); view_key[0] = 1; }   // a loud sine (layer 1 held the silent R)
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
      frame(); const int main_off = count((unsigned short)LIGHT[2]) + count((unsigned short)LIGHT[3]), se = count((unsigned short)KNOB_COLOUR[0]) + count((unsigned short)KNOB_COLOUR[1]);
      click(CLICK_OCHRE, 1); frame(); const int loop_off = count((unsigned short)LIGHT[2]) + count((unsigned short)LIGHT[3]); ppm("page_loop_off.ppm");
      mores[0][mi(0, F_LOOP)] = 1; frame(); int span = 0; for (int x = WAVE_X; x < WAVE_X + WAVE_W; ++x) if (fb[WAVE1_Y + WAVE_H - 5][x] == (unsigned short)INK) ++span;   // v0.14: the loop's dimension line
      const int fz0 = count((unsigned short)FADE_FILL);
      const u32 le_was = pos_of(mores[0], 0, F_LEND), ls_was = pos_of(mores[0], 0, F_LSTART);
      CHECK(click(CLICK_OCHRE) == 1 && loop_view == VIEW_SOUND, "v0.33b: SOUND (its grey knob: the loop's FADE)");
      turn(2, 1024); frame(); turn(2, 3 * 1024); frame(); click(CLICK_RED); turn(2, 1024); frame(); click(CLICK_RED); frame();
      CHECK(mores[0][M_FADE] == 16 && mores[0][M_FADE + 1] == 1 && pos_of(mores[0], 0, F_LEND) == le_was && pos_of(mores[0], 0, F_LSTART) == ls_was, "v0.33b SOUND fades on grey: fade 1 (+1, then fast +15: %d), a red click, fade 2 (%d); the loop points stay", mores[0][M_FADE], mores[0][M_FADE + 1]);
      turn(2, 1024, 1); frame(); CHECK(mores[0][M_FADE] == 17, "v0.33b: with shift one a detent (%d)", mores[0][M_FADE]); turn(2, -1024, 1);
      frame(); const int fz = count((unsigned short)FADE_FILL); ppm("page_loop_fade.ppm");
      click(CLICK_OCHRE); turn(2, 1024); frame();
      CHECK(loop_view == VIEW_EDIT && mores[0][M_FADE] == 16 && pos_of(mores[0], 0, F_LSTART) == snap_turn(region(0, 0) + HEAD, 1, lay_frames[0], 11u * 256u), "v0.33: back on EDIT, grey moves loop start 1 (a page on, snapped: %u)", pos_of(mores[0], 0, F_LSTART));
      click(CLICK_OCHRE, 1);
      CHECK(main_off > 20 && se > 20 && loop_off > 20 && span > 30 && fz0 == 0 && fz > 100, "v0.10: loop points dotted on the main view (%d px) and in LOOP (%d), start / end in the knobs' colours (%d), span %d px, crossfade shading %d then %d px", main_off, loop_off, se, span, fz0, fz);
      mores[0][mi(0, F_LOOP)] = 0; mores[0][M_FADE] = mores[0][M_FADE + 1] = 0; frame(); }
    {   // v0.33b (Krikor): the markers follow EDIT's knobs for both layers: start blue, end ochre, loop points light grey / red
        auto cnt2 = [](int y0, unsigned short c) { int n = 0; for (int y = y0; y < y0 + WAVE_H; ++y) for (int x = WAVE_X; x < WAVE_X + WAVE_W; ++x) if (fb[y][x] == c) ++n; return n; };
        mores[0][mi(1, F_START)] = 1; mores[0][mi(1, F_END)] = 3; frame();
        const int b2 = cnt2(WAVE2_Y, KNOB_COLOUR[0]), o2 = cnt2(WAVE2_Y, KNOB_COLOUR[1]), g2 = cnt2(WAVE2_Y, KNOB_COLOUR[2]), r2 = cnt2(WAVE2_Y, KNOB_COLOUR[3]), l2 = cnt2(WAVE2_Y, LIGHT[2]) + cnt2(WAVE2_Y, LIGHT[3]), old2 = cnt2(WAVE2_Y, LIGHT[0]) + cnt2(WAVE2_Y, LIGHT[1]);
        CHECK(b2 > 20 && o2 > 20 && g2 == 0 && r2 == 0 && l2 > 20 && old2 == 0, "v0.33b: layer 2's markers: start blue (%d px), end ochre (%d), loop points light grey / red (%d); no grey / red ticks (%d %d), no old lights (%d)", b2, o2, l2, g2, r2, old2);
        mores[0][mi(1, F_START)] = 0; mores[0][mi(1, F_END)] = 4095; frame(); }
    // v0.10: layer 2 without a sample of its own: layer 1 taller, layer 2 a line ("drop here" beside its number when chosen)
    { const unsigned keep2 = lay_frames[1]; lay_frames[1] = 0; frame(); const unsigned short c = fb[WAVE1_Y + 70][WAVE_X + 200];
      CHECK(c != 0, "v0.10: layer 2 empty: layer 1's box reaches row %d", WAVE1_Y + 70);
      click(CLICK_RED); frame(); ppm("page_layer2_empty.ppm");
      int dropping = 0; for (int y = KEYS_Y + 1; y < KEYS_Y + 10; ++y) for (int x = 15; x < 42; ++x) if (fb[y][x] == (unsigned short)WHITE) ++dropping;   // v0.28: "2 drop" left of the keyboard (v0.30: "DROP", 6x9)
      int kb = 0; for (int x = KB_X; x < KB_X + KBW; ++x) if (fb[KEYS_Y + 9][x] != 0) ++kb;
      loop_view = VIEW_SOUND; turn(3, 1024); frame(); loop_view = VIEW_NONE;
      CHECK(dropping > 60 && mores[0][vi(1, V_MODE)] == 0, "v0.10: \"drop\" beside layer 2's number when chosen (v0.28: left of the keyboard, v0.30 DROP 6x9, %d px); its PLAY MODE not turned (it plays layer 1's way)", dropping);
      CHECK(kb > 300, "v0.28: the keyboard drawn with layer 2 empty (%d px of its bottom row)", kb);
      click(CLICK_RED); lay_frames[1] = keep2; frame(); }
    // erase (v0.33: shift + red, any page): one click arms, a second one erases; once alone, or two 200 frames apart, do not
    mores[0][mi(0, F_LOOP)] = 1; mores[0][mi(0, F_START)] = 12; mores[0][mi(0, F_END)] = 30; mores[0][vi(0, V_VOL)] = 60; mores[0][vi(0, V_TUNE)] = 300; mores[0][vi(0, V_MODE)] = IL_PPF;
    const int id1 = mores[0][M_ID1];
    CHECK(key(CLICK_RED, OP1F_DOWN_SHIFT, 1) == 1 && drop_target == 0, "shift + red click taken, the drop layer unchanged"); key(CLICK_RED, OP1F_UP, 1);
    frame(1); ppm("page_erase_armed.ppm");
    CHECK(erase_armed && mores[0][M_ID1] == id1 && lay_frames[0] > 0, "one click: armed, nothing erased");
    for (int i = 0; i < 200; ++i) frame();
    click(CLICK_RED, 1); frame();
    CHECK(mores[0][M_ID1] == id1 && lay_frames[0] > 0 && erase_armed, "a second click 200 frames later: armed again, nothing erased");
    click(CLICK_GREY, 1); frame(); click(CLICK_RED, 1); frame(); frame();
    CHECK(loop_view == VIEW_KEYMAP, "v0.33: the second click on EDIT MAP's KEYMAP (shift + grey click went there)");
    { char nm[16]; ill_name(nm, (u32)id1);
      CHECK(mores[0][M_ID1] == 0 && mores[0][M_KIND1] == 0 && lay_frames[0] == 0 && has_file(nm), "two clicks: layer 1 erased (its id 0, kind 0, no frames), its file %s still there (erased by the next load or save)", nm);
      bool starts_back = true; for (int i = 0; i < 9; ++i) if (mores[0][i] != mstarts[i]) starts_back = false;
      CHECK(starts_back && mores[0][vi(0, V_VOL)] == 49 && mores[0][vi(0, V_TUNE)] == 0 && mores[0][vi(0, V_MODE)] == IL_FWD && mores[0][M_ID2] == 0xabc,
            "v0.5: layer 1's loop, start, end, VOLUME, TUNE, MODE back to their starts; layer 2 untouched"); }
    frame(); ppm("page_erased.ppm"); click(CLICK_GREY, 1);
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
    { loop_view = VIEW_NONE; mores[0][M_OUT] = 0; double pk0, pk6, pk24; params[0][P_MIX] = 50; params[0][P_FREQ] = 99;
      const double r0 = render_note(0, 40, &pk0);
      CHECK(turn(3, 1024) == 0, "v0.33: the red knob is the unit's (LAYER MIX)");
      CHECK(turn(3, 6 * 1024, 1) == 1, "v0.33: shift + red on MAIN is the pack's (OUTPUT)"); frame();
      const double r6 = render_note(0, 40, &pk6);
      CHECK(mores[0][M_OUT] == 6 && fabs(20 * log10(r6 / r0) - 6) < 0.1, "OUTPUT +6 dB: %d, the level %+.2f dB", mores[0][M_OUT], 20 * log10(r6 / r0));
      frame(1); ppm("page_output.ppm");
      turn(3, 40 * 1024, 1); frame();
      const double r24 = render_note(0, 40, &pk24);
      CHECK(mores[0][M_OUT] == 24 && pk24 <= 1.0 && r24 > r6, "OUTPUT held at +24 dB; the output held at full scale (peak %.3f, rms %+.1f dB)", pk24, 20 * log10(r24 / r0));
      mores[0][M_OUT] = 0; }
    {   // the loop end zoomed: the column left of the middle shows the frame before the loop end, the middle the loop start
      mores[0][mi(0, F_LOOP)] = 1; mores[0][mi(0, F_LSTART)] = 1; mores[0][mi(0, F_LSTART) + 1] = 0; mores[0][mi(0, F_LEND)] = 3; mores[0][mi(0, F_LEND) + 1] = 100;
      click(CLICK_OCHRE, 1);
      CHECK(loop_view == VIEW_EDIT, "EDIT");
      turn(3, 1024, 1); frame(1);
      const int le = 3 * 256 + 101, ls = 256;
      CHECK(lay_frames[0] > 4u * 256u && mores[0][mi(0, F_LEND) + 1] == 101, "shift + red: loop end 1 a frame on (%d; layer %u frames)", mores[0][mi(0, F_LEND) + 1], (unsigned)lay_frames[0]);
      int red = 0, redx = -1; for (int x = WAVE_X; x < WAVE_X + WAVE_W; ++x) if (fb[WAVE1_Y + 1][x] == (unsigned short)KNOB_COLOUR[3]) { ++red; redx = x; }
      CHECK(red == 1 && redx == WAVE_X + WAVE_W / 2 - 1, "the loop end's point at the join, left of the middle (column %d)", redx - WAVE_X);
      ppm("page_loop_join.ppm"); (void)le; (void)ls;
      click(CLICK_OCHRE, 1); }
    {   // v0.17: AUTO PAN (INPUT view, grey knob): each note the next of 8 places; 0: both sides as before (to the bit)
      loop_view = VIEW_NONE; mores[0][M_OUT] = 0; mores[0][M_PAN] = 0; params[0][P_MIX] = 50; params[0][P_FREQ] = 99;
      CHECK(turn(2, 1024, 1) == 1 && turn(2, 0) == 0, "v0.33: MAIN with shift takes grey (WIDTH, was AUTO PAN); without shift it is the unit's"); frame();
      CHECK(mores[0][M_PAN] == 1, "WIDTH 1 after a detent"); turn(2, 3 * 1024, 1); frame();
      CHECK(mores[0][M_PAN] == 16, "fast turn: 5 a detent (%d)", mores[0][M_PAN]); turn(2, 30 * 1024, 1); frame(1);
      CHECK(mores[0][M_PAN] == 100, "held at 100 (%d)", mores[0][M_PAN]); ppm("page_main_shift_width.ppm"); turn(2, -200 * 1024, 1); frame();
      CHECK(mores[0][M_PAN] == 0, "held at 0 (off)"); frame(1); ppm("page_main_shift_off.ppm");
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
      const int kv0 = mores[0][vi(0, V_VOL)], kv1 = mores[0][vi(1, V_VOL)]; mores[0][vi(0, V_VOL)] = mores[0][vi(1, V_VOL)] = 73;   // v0.33: the layers +24 dB (their level now set by the compensation)
      mores[0][M_OUT] = 24; mores[0][M_PAN] = 100; pan_next[0] = 3; { int pk = 0, sat = 1;
        for (int n = 0; n < 40; ++n) { blk(&va, oa, 32, n == 0 ? OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS : 0); for (int k = 0; k < 256; ++k) { const int a = oa[k] < 0 ? -oa[k] : oa[k]; if (a > pk) pk = a; } }
        sat = pk > 2000000000; CHECK(sat, "OUTPUT +24 dB with AUTO PAN 100 (left +2.6 dB): held at full scale, no wrap (peak %d)", pk); }
      mores[0][vi(0, V_VOL)] = kv0; mores[0][vi(1, V_VOL)] = kv1;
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
      CHECK(turn(0, 1024, 1) == 1, "v0.33: MAIN with shift takes blue (MOD amount)"); frame();
      CHECK(mores[0][M_MOD] == 1, "the amount 1 after a detent"); turn(0, 3 * 1024, 1); frame();
      CHECK(mores[0][M_MOD] == 16, "fast turn: 5 a detent (%d)", mores[0][M_MOD]); turn(0, 300 * 1024, 1); frame();
      CHECK(mores[0][M_MOD] == 100, "held at 100"); turn(0, -300 * 1024, 1); frame();
      int types[5]; for (int i = 0; i < 5; ++i) { types[i] = mores[0][M_MODT]; turn(1, 1024, 1); frame(); }
      CHECK(loop_view == VIEW_NONE && mores[0][M_MOD] == 0 && types[0] == 0 && types[1] == 1 && types[2] == 2 && types[3] == 3 && types[4] == 3, "v0.33: shift + ochre turned: MOD TYPE ring, fm, am, sync, held at sync (%d %d %d %d %d)", types[0], types[1], types[2], types[3], types[4]);
      turn(1, -1024, 1); frame(); CHECK(mores[0][M_MODT] == 2, "and back: am");
      mores[0][M_MOD] = 40; mores[0][M_MODT] = 1; frame(1); ppm("page_main_shift_mod.ppm"); mores[0][M_MOD] = 0;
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
    {   // v0.20: factory presets (illusions_presets.h): a sound with a code and its values at their starts gets the preset
        const u32 S = 5, T = 6; const IlPreset* pr = 0; for (u32 i = 0; i < (u32)IL_PRESET_COUNT; ++i) if (IL_PRESET[i].more[M_ID2]) pr = &IL_PRESET[i];
        if (!pr) {   // v0.31: no presets in this pack (the test sounds taken out, the factory ones to come): a code is set back
            riding |= 1u << T; for (int i = 0; i < (int)MORES; ++i) mores[T][i] = IL_MORE_START[i];
            params[T][P_PRESET] = 32704; for (int i = 0; i < PRESET_GIVE_UP + 2; ++i) frame();   // "sine", left on a unit by v0.25-v0.30
            CHECK(IL_PRESET_COUNT == 0 && params[T][P_PRESET] == 0 && mores[T][M_ID1] == 0 && presets_applied == 0, "v0.31: no presets in this pack: a test sound left on the unit (code 32704) set back to 0, nothing given");
            riding &= ~(1u << T);
        } else {
        CHECK(pr != 0, "a test preset with two layers of its own (%s)", pr ? pr->name : "none");
        for (int i = 0; i < (int)MORES; ++i) mores[S][i] = mores[T][i] = IL_MORE_START[i];
        const size_t files_before = files.size();
        riding |= (1u << S) | (1u << T); params[S][P_PRESET] = pr->code;
        frame();
        int same = 1; for (int i = 0; i < (int)MORES; ++i) if (mores[S][i] != pr->more[i]) same = 0;
        CHECK(same && presets_applied == 1, "after one frame the sound holds the preset's %d more values", (int)MORES);
        // the base puts the loaded sound's values in place a frame later (its starts): given again
        for (int i = 0; i < (int)MORES; ++i) mores[S][i] = IL_MORE_START[i];
        frame(); same = 1; for (int i = 0; i < (int)MORES; ++i) if (mores[S][i] != pr->more[i]) same = 0;
        CHECK(same && presets_applied == 2 && params[S][P_PRESET] == pr->code, "values put back to their starts after it (a late load): given again, the code kept");
        int n = 0; while ((params[S][P_PRESET] != 0 || job.kind != JOB_NONE || !lay_frames[2 * S] || !lay_frames[2 * S + 1]) && n < 400) { frame(); ++n; }
        CHECK(params[S][P_PRESET] == 0 && n >= PRESET_HOLD - 1, "the code set back to 0 after the values held (%d frames)", n);
        const IlPresetFile* f1 = preset_file((u32)pr->more[M_ID1]); const IlPresetFile* f2 = preset_file((u32)pr->more[M_ID2]);
        CHECK(f1 && f2 && lay_frames[2 * S] == get_u32(f1->data + 40) && lay_frames[2 * S + 1] == get_u32(f2->data + 40) && il_udiv(1000000u, lay_st[2 * S]) == get_u32(f1->data + 24) && il_udiv(1000000u, lay_st[2 * S + 1]) == get_u32(f2->data + 24),   // v0.40: WAV
              "both layers from the pack: %u frames at %u us, %u at %u us", (unsigned)lay_frames[2 * S], (unsigned)lay_st[2 * S], (unsigned)lay_frames[2 * S + 1], (unsigned)lay_st[2 * S + 1]);
        CHECK(memcmp(region(S, 0), f1->data, f1->bytes) == 0 && memcmp(region(S, 1), f2->data, f2->bytes) == 0, "the layers' codes are the pack's, to the byte");
        CHECK(files.size() == files_before, "no file written for a factory layer");
        double pk2; const double rr = render_note(S, 100, &pk2); CHECK(rr > 0.005, "a note of the preset sounds: rms %.3f, peak %.3f", rr, pk2);
        // a restart: the sound (now with the ids, code 0) loads its layers from the pack again
        for (u32 l = 0; l < 2; ++l) { lay_frames[2 * S + l] = 0; have[2 * S + l].valid = 0; memset(region(S, l), 0, 64); }
        n = 0; do { frame(); ++n; } while ((job.kind != JOB_NONE || !lay_frames[2 * S] || !lay_frames[2 * S + 1]) && n < 50);
        CHECK(lay_frames[2 * S] && lay_frames[2 * S + 1] && memcmp(region(S, 0), f1->data, 64) == 0 && presets_applied == 2, "after a restart both layers back from the pack, the preset not given again");
        // a sound with values of its own and a code: never touched, its code put back to 0 after about a second
        mores[T][vi(0, V_VOL)] = 60; params[T][P_PRESET] = pr->code;
        for (int i = 0; i < PRESET_GIVE_UP + 2; ++i) frame();
        CHECK(params[T][P_PRESET] == 0 && mores[T][vi(0, V_VOL)] == 60 && mores[T][M_ID1] == 0 && presets_refused == 1, "a sound with values of its own keeps them; its code goes back to 0");
        // value 6 under 32001 (an older sound's leftover knob word): never touched
        mores[T][vi(0, V_VOL)] = 49; params[T][P_PRESET] = 4711;
        for (int i = 0; i < 2 * PRESET_GIVE_UP; ++i) frame();
        CHECK(params[T][P_PRESET] == 4711 && mores[T][M_ID1] == 0, "value 6 at 4711 (under the codes): untouched");
        // a code of no preset of this version (a test sound left on the unit): set back to 0, nothing given
        params[T][P_PRESET] = 32767; for (int i = 0; i < PRESET_GIVE_UP + 2; ++i) frame();
        CHECK(params[T][P_PRESET] == 0 && mores[T][M_ID1] == 0, "a code no preset has: set back to 0, the sound left as it is");
        // every preset of the table: given on a fresh sound, its layers loaded
        int all = 1;
        for (u32 k = 0; k < (u32)IL_PRESET_COUNT; ++k) {
            for (int i = 0; i < (int)MORES; ++i) mores[T][i] = IL_MORE_START[i];
            params[T][P_PRESET] = IL_PRESET[k].code;
            n = 0; while ((params[T][P_PRESET] || job.kind != JOB_NONE) && n < 400) { frame(); ++n; }
            for (int i = 0; i < (int)MORES; ++i) if (mores[T][i] != IL_PRESET[k].more[i]) all = 0;
            if (IL_PRESET[k].more[M_ID1] && lay_frames[2 * T] != get_u32(preset_file((u32)IL_PRESET[k].more[M_ID1])->data + 40)) all = 0;   // v0.40: the WAV's data size
            // v0.34: each preset's note sounds; with a modulation, the same note at MOD 0 comes out otherwise
            riding |= 1u << T; double pk3; const double r1 = render_note(T, 60, &pk3); const double sg1 = render_sig; int moved = 1;
            const int amt = mores[T][M_MOD];
            if (amt) { mores[T][M_MOD] = 0; render_note(T, 60, &pk3); moved = render_sig != sg1; mores[T][M_MOD] = amt; }
            CHECK(r1 > 0.003 && moved, "v0.34: preset %s sounds (rms %.3f)%s", IL_PRESET[k].name, r1,
                  amt ? (moved ? ", its modulation changes it" : ", its modulation does NOT change it") : "");
        }
        CHECK(all, "each of the %d presets given and its layer 1 loaded", (int)IL_PRESET_COUNT);
        // the ids of the factory layers: names never asked of the disk; a drop never takes one (the range 0xffc0..)
        int ids = 1; for (u32 i = 0; i < (u32)IL_PRESET_FILE_COUNT; ++i) if (IL_PRESET_FILE[i].id < (u32)IL_PRESET_ID_LOW || IL_PRESET_FILE[i].id > 0xfffeu) ids = 0;
        CHECK(ids, "the factory layers' ids are in 0xffc1..0xfffe");
        riding &= ~((1u << S) | (1u << T));
        }
    }
    {   // v0.21 keymap (v0.33: EDIT MAP, shift + grey click; grey click KEYMAP <> VEL), its knobs and clicks, the zones in render
        loop_view = VIEW_NONE; frame();
        click(CLICK_GREY, 1); frame();
        CHECK(loop_view == VIEW_KEYMAP, "v0.33: shift + grey click: EDIT MAP on its first page, KEYMAP");
        click(CLICK_GREY); frame();
        CHECK(loop_view == VIEW_VEL, "v0.33: in KEYMAP a grey click: VEL");
        click(CLICK_GREY); frame();
        CHECK(loop_view == VIEW_KEYMAP, "v0.33: in VEL a grey click: back to KEYMAP");
        click(CLICK_GREY); click(CLICK_GREY, 1); frame();
        CHECK(loop_view == VIEW_NONE, "v0.33: in VEL shift + grey click: MAIN");
        click(CLICK_GREY, 1); frame();
        CHECK(loop_view == VIEW_KEYMAP, "v0.33: MAIN -> EDIT MAP again: KEYMAP (its first page)");
        CHECK(click(CLICK_OCHRE, 1) == 0 && click(CLICK_BLUE, 1) == 0 && loop_view == VIEW_KEYMAP, "v0.33 KEYMAP: shift + ochre / blue clicks are not the page's");
        for (int i = (int)M_KEYS; i < (int)MORES_V35; ++i) mores[0][i] = IL_MORE_START[i];   // v0.40: the keys / vel values only (not the file kinds)
        CHECK(mores[0][M_KEYS] == 0 && mores[0][M_SPLIT] == 60 && mores[0][M_XFADE] == 12 && mores[0][M_XOFF] == 0 && mores[0][M_KMOD] == 0, "v0.21: the starts: off, split c4, xfade 12, offset 0, mod on");
        ppm("page_keys_off.ppm");
        key(CLICK_BLUE, OP1F_DOWN); key(CLICK_BLUE, OP1F_UP); frame();
        CHECK(mores[0][M_KEYS] == 1, "v0.21: a blue click: keys on");
        int km[3]; for (int i = 0; i < 3; ++i) { click(CLICK_OCHRE); frame(); km[i] = mores[0][M_KMOD]; }
        CHECK(km[0] == 1 && km[1] == 2 && km[2] == 0 && loop_view == VIEW_KEYMAP, "v0.33: ochre clicks (was grey): mod off, follows the fade, on (%d %d %d)", km[0], km[1], km[2]);
        turn(0, 1024); frame(); turn(1, 1024); frame(); turn(1, 1024, 1); frame(); turn(2, -1024); frame(); turn(3, 3 * 1024); frame();
        CHECK(mores[0][M_SPLIT] == 61 && mores[0][M_XFADE] == 13 && mores[0][M_XOFF] == 1 && mores[0][M_OCT1] == -1 && mores[0][M_OCT2] == 3,
              "v0.21: blue split +1, ochre xfade +1, shift + ochre offset +1, grey oct 1 -1, red oct 2 +3 (v0.22: up to +4) (%d %d %d %d %d)",
              mores[0][M_SPLIT], mores[0][M_XFADE], mores[0][M_XOFF], mores[0][M_OCT1], mores[0][M_OCT2]);
        turn(3, 3 * 1024); frame(); turn(2, -9 * 1024); frame();
        CHECK(mores[0][M_OCT2] == 4 && mores[0][M_OCT1] == -4, "v0.22: oct 2 held at +4, oct 1 at -4 (%d %d)", mores[0][M_OCT2], mores[0][M_OCT1]);
        turn(1, -48 * 1024); frame(); turn(1, -60 * 1024, 1); frame(); turn(0, 200 * 1024); frame();
        CHECK(mores[0][M_XFADE] == 0 && mores[0][M_XOFF] == -24 && mores[0][M_SPLIT] == 127, "v0.21: held at xfade 0, offset -24, split 127");
        mores[0][M_SPLIT] = 60; mores[0][M_XFADE] = 12; mores[0][M_XOFF] = 0; mores[0][M_OCT1] = mores[0][M_OCT2] = 0; frame(); ppm("page_keys_on.ppm");
        frame(1); ppm("page_keys_shift.ppm");
        // render: the weights a note gets (in the voice), latched at its start
        const unsigned keep2 = lay_frames[1];
        CHECK(lay_frames[0] > 0 && lay_frames[1] > 0, "v0.21: slot 1 has two layers of its own for the render checks (%u, %u)", (unsigned)lay_frames[0], (unsigned)lay_frames[1]);
        static IlVoice kv; static int ko[256];
        auto step_of = [](double note) { return (unsigned)(4294967296.0 * 440.0 * pow(2.0, (note - 69.0) / 12.0) / 88200.0); };
        auto play = [&](double note, int blocks, unsigned begin) { Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.rate = 88200; b.block.out = ko;
            b.block.values = params[0]; b.block.state = &kv; b.more = mores[0]; b.more_count = MORES;
            for (int n = 0; n < blocks; ++n) { b.block.step = step_of(note); b.block.events = n == 0 ? begin : 0; illusions_render(&b.block); } };
        const unsigned BEG = OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS;
        play(48, 2, BEG); const unsigned a2 = kv.keys[2], a3 = kv.keys[3];
        play(72, 2, BEG); const unsigned b2 = kv.keys[2], b3 = kv.keys[3];
        play(60, 2, BEG); const unsigned c2 = kv.keys[2], c3 = kv.keys[3];
        CHECK(a2 == 32768 && a3 == 0 && b2 == 0 && b3 == 32768 && c2 == 23170 && c3 == 23170,
              "v0.21: xfade 12 on c4: c3 layer 1 alone, c5 layer 2 alone, c4 both at -3 dB (%u/%u %u/%u %u/%u)", a2, a3, b2, b3, c2, c3);
        play(70, 3, 0);
        CHECK(kv.keys[0] == 61 && kv.keys[2] == 23170, "v0.21: a bend during the note does not move it (latched note %u)", kv.keys[0] - 1u);
        mores[0][M_XFADE] = 0; play(59, 2, BEG); const unsigned d3 = kv.keys[3]; play(60, 2, BEG);
        CHECK(d3 == 0 && kv.keys[3] == 32768, "v0.21: xfade 0: a hard split, layer 2 from c4 up");
        mores[0][M_XFADE] = 12; mores[0][M_XOFF] = 6; play(60, 2, BEG); const unsigned e2 = kv.keys[2]; play(66, 2, BEG);
        CHECK(e2 == 32768 && kv.keys[2] == 23170, "v0.21: offset +6: the fade from c4 to c5, its middle at f#4");
        mores[0][M_XOFF] = 0;
        mores[0][M_KMOD] = 2; unsigned f[5]; const int fn[5] = {53, 54, 58, 62, 72};
        for (int i = 0; i < 5; ++i) { play(fn[i], 2, BEG); f[i] = kv.keys[4]; }
        CHECK(f[0] == 0 && f[1] == 0 && f[2] > 16000 && f[2] < 17000 && f[3] == 32768 && f[4] == 32768,
              "v0.21: mod follows: none under the fade (f3, f#3), half at 51 %% of 65 %% (a#3: %u), full from 65 %% (d4, c5)", f[2]);
        mores[0][M_KMOD] = 1; play(48, 2, BEG);
        CHECK(kv.keys[4] == 0, "v0.21: mod off with keys on: none on any note");
        mores[0][M_KMOD] = 0; play(48, 2, BEG);
        CHECK(kv.keys[4] == 32768, "v0.21: mod on: as without keys");
        // octaves: layer 1's position moves twice as far at oct +1
        mores[0][M_OCT1] = 0; play(48, 1, BEG); play(48, 8, 0); const unsigned p0 = kv.idx[0];
        mores[0][M_OCT1] = 1; play(48, 1, BEG); play(48, 8, 0); const unsigned p1 = kv.idx[0];
        mores[0][M_OCT1] = 0;
        CHECK(p1 > p0 && (double)p1 / (p0 ? p0 : 1) > 1.6, "v0.21: oct 1 +1: layer 1 twice as fast (positions %u, %u)", p0, p1);
        // keys off = the same sound as a sound without the KEYS values (an older sound); layer 2 without its own: no effect
        auto take = [&](unsigned cnt, std::vector<int>* o) { Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.rate = 88200; b.block.out = ko;
            b.block.values = params[0]; b.block.state = &kv; b.more = mores[0]; b.more_count = cnt; o->clear();
            for (int n = 0; n < 40; ++n) { b.block.step = step_of(64); b.block.events = n == 0 ? BEG : 0; illusions_render(&b.block); o->insert(o->end(), ko, ko + 256); } };
        std::vector<int> o1, o2, o3;
        mores[0][M_KEYS] = 0; take(MORES, &o1); take(34, &o2);
        CHECK(o1 == o2, "v0.21: keys off sounds as a v0.20 sound (34 values)");
        mores[0][M_KEYS] = 1; mores[0][M_OCT1] = 1; take(MORES, &o3);
        CHECK(o3 != o1, "v0.21: keys on with oct 1 +1 changes the sound");
        lay_frames[1] = 0; take(MORES, &o3); mores[0][M_KEYS] = 0; take(MORES, &o1);
        CHECK(o3 == o1, "v0.21: layer 2 without a sample of its own: keys change nothing");
        lay_frames[1] = keep2; mores[0][M_OCT1] = 0; mores[0][M_KEYS] = 1; frame();
        {   // v0.22: the note heard, not the glided step of the first block (Krikor: hard split on c5, a scale going up kept
            // layer 1 over the split, going down layer 2 under it)
            auto hear = [](unsigned n) { Op1fNote e = {}; e.bytes = sizeof e; e.what = OP1F_NOTE_BEGINS; e.host = 0; e.note = n; e.velocity = 100; illusions_note(&e); };
            auto glide = [&](IlVoice* vv, const double* st, int nb, unsigned begin) { Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.rate = 88200; b.block.out = ko;
                b.block.values = params[0]; b.block.state = vv; b.more = mores[0]; b.more_count = MORES;
                for (int n = 0; n < nb; ++n) { b.block.step = step_of(st[n]); b.block.events = n == 0 ? begin : 0; b.block.voice = vv == &kv ? 0 : 1; illusions_render(&b.block); } };
            mores[0][M_SPLIT] = 72; mores[0][M_XFADE] = 0; mores[0][M_XOFF] = 0;
            const double up[4] = {70.6, 72.3, 73, 73}, down[4] = {72.4, 71.4, 71, 71};
            hear(73); glide(&kv, up, 1, BEG); const unsigned u0 = kv.keys[0], u3 = kv.keys[3]; glide(&kv, up + 1, 3, 0);
            CHECK(u0 == 74 && u3 == 32768 && kv.keys[0] == 74, "v0.22: c#5 heard, first block's step still gliding from below (a#4): layer 2 from the start (note %u, layer 2 %u)", u0 - 1u, u3);
            hear(71); glide(&kv, down, 1, BEG); const unsigned d0 = kv.keys[0], d2 = kv.keys[2]; glide(&kv, down + 1, 3, 0);
            CHECK(d0 == 72 && d2 == 32768 && kv.keys[0] == 72, "v0.22: b4 heard, first block gliding from above (c5): layer 1 from the start (note %u)", d0 - 1u);
            CHECK(lit_note[0][0] == 72, "v0.22: the lit key: b4 (%u)", (unsigned)lit_note[0][0]);
            glide(&kv, down + 3, 1, OP1F_VOICE_ENDS);
            CHECK(lit_note[0][0] == 0, "v0.22: key let go: no longer lit");
            glide(&kv, up, 1, BEG);                           // nothing heard (an extra sound): the step, as v0.21
            CHECK(kv.keys[0] == 72, "v0.22: no note heard: the step's note (a#4 + 0.6 -> b4: %u)", kv.keys[0] - 1u);
            static IlVoice kv2; memset(&kv2, 0, sizeof kv2);
            const double c1[6] = {68, 65, 62, 60, 60, 60}, c2[6] = {68, 71, 74, 76, 76, 76};   // a chord c4 + e5 from g#4: mixed up first
            hear(60); hear(76); glide(&kv, c1, 1, BEG); glide(&kv2, c2, 1, BEG);
            const unsigned m1 = kv.keys[0] - 1u, m2 = kv2.keys[0] - 1u;
            for (int n = 1; n < 6; ++n) { glide(&kv, c1 + n, 1, 0); glide(&kv2, c2 + n, 1, 0); }
            CHECK(kv.keys[0] == 61 && kv2.keys[0] == 77, "v0.22: a chord whose glide mixed the notes up at first (%u, %u) takes them right once the glide is over (%u, %u)", m1, m2, kv.keys[0] - 1u, kv2.keys[0] - 1u);
            const double o8[3] = {72, 72, 72}, o9[3] = {74, 74, 74};   // the sound an octave up: c4 heard, the step on c5
            hear(60); glide(&kv, o8, 3, BEG);
            hear(62); glide(&kv, o9, 1, BEG);
            CHECK(kv.keys[0] == 75, "v0.22: the sound's octave learned (c4 heard on c5), the next note right from its start (%u)", kv.keys[0] - 1u);
            heard_oct[0] = 0; memset((void*)lit_note, 0, sizeof lit_note);
            mores[0][M_SPLIT] = 60; mores[0][M_XFADE] = 12;
        }
        {   // v0.33 (Krikor): one VEL page (grey click from KEYMAP): one curve, DETUNE / MOD AMT at 0 off, a blue click sets MIX
            frame();
            CHECK(loop_view == VIEW_KEYMAP, "v0.33: EDIT MAP on KEYMAP");
            CHECK(click(CLICK_GREY) == 1 && loop_view == VIEW_VEL, "v0.33: a grey click: VEL"); frame();
            CHECK(mores[0][vm(KP_MIX, VF_ON)] == 0 && mores[0][vm(KP_MIX, VF_SPLIT)] == 64 && mores[0][vm(KP_MIX, VF_XFADE)] == 32, "v0.23: vel mix starts off, split 64, xfade 32");
            frame(); ppm("page_vel_mix_off.ppm");
            const int keys_was = mores[0][M_KEYS];
            click(CLICK_BLUE); frame();
            CHECK(mores[0][vm(KP_MIX, VF_ON)] == 1 && mores[0][vm(KP_MIX, VF_GREY)] == 0 && mores[0][M_KEYS] == keys_was, "v0.33: a blue click on VEL: MIX 1>2 (vel mix on, way 1>2), keymap untouched");
            const int kmod_was = mores[0][M_KMOD];
            CHECK(click(CLICK_OCHRE) == 0 && mores[0][M_KMOD] == kmod_was, "v0.33: an ochre click on VEL is not the page's; keymap's modulation untouched"); frame();
            turn(0, 1024); turn(1, 1024); turn(0, 4 * 1024, 1); frame();
            int shared = 1; for (u32 p = KP_MIX; p <= KP_MOD; ++p) if (mores[0][vm(p, VF_SPLIT)] != 65 || mores[0][vm(p, VF_XFADE)] != 33) shared = 0;
            CHECK(shared && mores[0][vm(KP_MIX, VF_RET)] == 16 && mores[0][vm(KP_DET, VF_RET)] == 0 && mores[0][vm(KP_MOD, VF_RET)] == 0,
                  "v0.34 VEL: blue split 65, ochre xfade 33 in vel mix, det and mod (one curve); shift + blue 4 fast detents: vel mix's own RETURN 16");
            turn(2, 5 * 1024); frame();
            CHECK(mores[0][vm(KP_DET, VF_GREY)] == 20 && mores[0][vm(KP_DET, VF_ON)] == 1 && mores[0][vm(KP_MOD, VF_ON)] == 0, "v0.33 VEL: grey DETUNE +20 (5 fast detents x 4): vel det on");
            turn(2, -5 * 1024); frame();
            CHECK(mores[0][vm(KP_DET, VF_GREY)] == 0 && mores[0][vm(KP_DET, VF_ON)] == 0, "v0.33 VEL: DETUNE back to 0: off");
            turn(3, 1024); frame(1); ppm("page_vel_shift.ppm");
            CHECK(mores[0][vm(KP_MOD, VF_GREY)] == 1 && mores[0][vm(KP_MOD, VF_ON)] == 1 && mores[0][vm(KP_DET, VF_GREY)] == 0, "v0.34 VEL: red MOD AMT +1: vel mod on; DETUNE untouched");
            turn(3, 300 * 1024); frame();
            CHECK(mores[0][vm(KP_MOD, VF_GREY)] == 100, "v0.23: vel mod amount held at +100");
            turn(3, -300 * 1024); frame();
            CHECK(mores[0][vm(KP_MOD, VF_GREY)] == -100 && mores[0][vm(KP_MOD, VF_ON)] == 1, "vel mod amount held at -100 (on)");
            turn(2, -3 * 1024); frame(); turn(2, -200 * 1024); frame();
            CHECK(mores[0][vm(KP_DET, VF_GREY)] == -99 && mores[0][vm(KP_DET, VF_ON)] == 1, "v0.23: vel det amount held at -99 (%d)", mores[0][vm(KP_DET, VF_GREY)]);
            turn(2, 1024, 1); turn(2, 1024, 1); frame();
            CHECK(mores[0][vm(KP_DET, VF_RET)] == 2 && mores[0][vm(KP_DET, VF_GREY)] == -99 && mores[0][vm(KP_MIX, VF_RET)] == 16 && mores[0][vm(KP_MOD, VF_RET)] == 0,
                  "v0.34 VEL: shift + grey: vel det's own RETURN 2 (two slow detents), its amount and the other returns untouched");
            turn(3, 200 * 1024, 1); frame();
            CHECK(mores[0][vm(KP_MOD, VF_RET)] == 127 && mores[0][vm(KP_MOD, VF_GREY)] == -100 && mores[0][vm(KP_DET, VF_RET)] == 2, "v0.34 VEL: shift + red: vel mod's RETURN held at 127, its amount untouched");
            turn(3, -200 * 1024, 1); turn(0, -200 * 1024, 1); frame();
            CHECK(mores[0][vm(KP_MOD, VF_RET)] == 0 && mores[0][vm(KP_MIX, VF_RET)] == 0, "v0.34 VEL: mod and mix returns down to 0 (off)");
            turn(1, 200 * 1024); turn(1, 3 * 1024, 1); frame(1); ppm("page_vel_offset.ppm");
            CHECK(mores[0][M_VOFF] == 12 && mores[0][vm(KP_MIX, VF_XFADE)] == 127 && mores[0][M_XOFF] == 0, "v0.34 VEL: shift + ochre: OFFSET +12 (3 fast detents), xfade and keymap's offset untouched");
            turn(1, 200 * 1024, 1); frame(); const int vo_hi = mores[0][M_VOFF]; turn(1, -400 * 1024, 1); frame();
            CHECK(vo_hi == 64 && mores[0][M_VOFF] == -64, "v0.34 VEL: OFFSET held at +64 / -64");
            mores[0][M_VOFF] = 0;
            CHECK(il_vel_t(80, 64, 0, 20) == 0u && il_vel_t(84, 64, 0, 20) == 65536u && il_vel_t(64, 64, 32, 0) == 32768u && il_vel_t(84, 64, 32, 20) == 32768u && il_vel_t(64, 64, 32, 0) == il_vel_t(64, 64, 32, 0),
                  "v0.34: il_vel_t with an offset: the split moves by it (hard split at 84; the fade's middle at 84)");
            {   // the offset reaches the voice: vel mix at velocity 74, split 64, xfade 0: layer 2 with offset 0, layer 1 with +20
                IlVoice lv; int mm[MORES]; for (int i = 0; i < (int)MORES; ++i) mm[i] = mores[0][i];
                mm[vm(KP_MIX, VF_ON)] = 1; mm[vm(KP_MIX, VF_GREY)] = 0; mm[vm(KP_MIX, VF_SPLIT)] = 64; mm[vm(KP_MIX, VF_XFADE)] = 0;
                mm[M_VOFF] = 0; vel_latch(&lv, mm, MORES, 74 << 24); const unsigned s0 = lv.vel[1];
                mm[M_VOFF] = 20; vel_latch(&lv, mm, MORES, 74 << 24); const unsigned s1 = lv.vel[1];
                CHECK(s0 == 65537u && s1 == 1u, "v0.34: the offset in the voice (vel mix share at velocity 74: %u with 0, %u with +20)", s0, s1);
            }
            {   // v0.35 (Krikor): vel mix off with vel det / mod on: its blue value grey; on: blue
                const int on_was = mores[0][vm(KP_MIX, VF_ON)], det_was = mores[0][vm(KP_DET, VF_ON)];
                mores[0][vm(KP_MIX, VF_ON)] = 0; mores[0][vm(KP_DET, VF_ON)] = 1; frame(); const unsigned c_off = val_c[0], c_x = val_c[1];
                mores[0][vm(KP_MIX, VF_ON)] = 1; frame(); const unsigned c_on = val_c[0];
                CHECK(c_off == GREY && c_x == KNOB_COLOUR[1] && c_on == KNOB_COLOUR[0], "v0.35 VEL: vel mix off (det on): the blue value grey, xfade still lit; mix on: blue");
                mores[0][vm(KP_MIX, VF_ON)] = on_was; mores[0][vm(KP_DET, VF_ON)] = det_was; frame();
            }
            turn(1, -200 * 1024); turn(1, 200 * 1024); frame();
            CHECK(mores[0][vm(KP_MIX, VF_XFADE)] == 127 && mores[0][M_XFADE] == 12, "v0.23: vel xfade held at 127, keymap's xfade untouched");
            frame(); ppm("page_vel_mix_on.ppm");
            int mx[3][2]; for (int i = 0; i < 3; ++i) { click(CLICK_BLUE); frame(); mx[i][0] = mores[0][vm(KP_MIX, VF_ON)]; mx[i][1] = mores[0][vm(KP_MIX, VF_GREY)]; }
            CHECK(mx[0][0] == 1 && mx[0][1] == 1 && mx[1][0] == 0 && mx[2][0] == 1 && mx[2][1] == 0, "v0.33: blue clicks: MIX 2>1, off, 1>2 (%d/%d %d %d/%d)", mx[0][0], mx[0][1], mx[1][0], mx[2][0], mx[2][1]);
            {   // a sound saved with three curves: VEL opens on vel mix's, put into det / mod; their "on" follows their amount
                click(CLICK_GREY); frame();
                mores[0][vm(KP_DET, VF_SPLIT)] = 10; mores[0][vm(KP_MOD, VF_XFADE)] = 3; mores[0][vm(KP_DET, VF_ON)] = 0; mores[0][vm(KP_DET, VF_GREY)] = 30; mores[0][vm(KP_MOD, VF_ON)] = 1; mores[0][vm(KP_MOD, VF_GREY)] = 0;
                click(CLICK_GREY); frame();
                CHECK(mores[0][vm(KP_DET, VF_SPLIT)] == mores[0][vm(KP_MIX, VF_SPLIT)] && mores[0][vm(KP_MOD, VF_XFADE)] == mores[0][vm(KP_MIX, VF_XFADE)] && mores[0][vm(KP_DET, VF_ON)] == 1 && mores[0][vm(KP_MOD, VF_ON)] == 0,
                      "v0.33: VEL opened on a sound with three curves: det / mod take vel mix's; det on (amount 30), mod off (amount 0)"); }
            CHECK(click(CLICK_GREY) == 1 && loop_view == VIEW_KEYMAP, "v0.33: a grey click on VEL: KEYMAP");
            for (unsigned i = 0; i < 15u; ++i) mores[0][M_VEL + i] = IL_MORE_START[M_VEL + i];
            // render: everything at the note's start, from the block's velocity
            auto vplay = [&](IlVoice* vv, double note, int vel, int blocks, unsigned begin, std::vector<int>* o) {
                Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.rate = 88200; b.block.out = ko;
                b.block.values = params[0]; b.block.state = vv; b.more = mores[0]; b.more_count = MORES; b.block.velocity = vel << 24;
                if (o) o->clear();
                for (int n = 0; n < blocks; ++n) { b.block.step = step_of(note); b.block.events = n == 0 ? begin : 0; illusions_render(&b.block); if (o) o->insert(o->end(), ko, ko + 256); } };
            const int K = M_KEYS; mores[0][K] = 0;
            // v0.24: the weights / offsets from the voice's words (vel[1] the share + 1, vel[2] the offsets, vel[3..4] the places)
            auto vw = [&](const IlVoice& vv, int l) -> unsigned { if (!vv.vel[1]) return 32768u; const unsigned sh = vel_share(&vv); return (unsigned)il_qsin(l ? sh : 65536u - sh); };
            std::vector<int> r0, r1, r2, r3;
            vplay(&kv, 64, 100, 40, BEG, &r0); const unsigned lv[5] = {kv.vel[0], kv.vel[1], kv.vel[2], kv.vel[3], kv.vel[4]}; take(MORES_V21, &r1);
            CHECK(r0 == r1, "v0.23: all vel pages off: the sound of a v0.22 sound (41 values)");
            CHECK(lv[0] == 101 && lv[1] == 0 && lv[2] == 0 && lv[3] == 0 && lv[4] == 0, "v0.23: velocity 100 latched, pages off: full weights, no offsets");
            CHECK(kv.vel[0] == 1, "v0.23: a block at velocity 0 latched as 0 (+1)");
            mores[0][vm(KP_MIX, VF_ON)] = 1;
            unsigned w[6][2]; const int vv_[3] = {32, 64, 100};
            for (int i = 0; i < 3; ++i) { vplay(&kv, 64, vv_[i], 2, BEG, 0); w[i][0] = vw(kv, 0); w[i][1] = vw(kv, 1); }
            CHECK(w[0][0] == 32768 && w[0][1] == 0 && w[1][0] == 23170 && w[1][1] == 23170 && w[2][0] == 0 && w[2][1] == 32768,
                  "v0.23: vel mix 64 / 32: soft layer 1, 64 both at -3 dB, hard layer 2 (%u/%u %u/%u %u/%u)", w[0][0], w[0][1], w[1][0], w[1][1], w[2][0], w[2][1]);
            {   // v0.24 the return at key-up (v0.23's velocity band dropped)
                mores[0][vm(KP_MIX, VF_RET)] = 64;          // IL_RET_INC[64] 301: 218 blocks (~316 ms)
                vplay(&kv, 64, 100, 2, BEG, 0); vplay(&kv, 64, 100, 30, 0, 0);
                CHECK(kv.vel[3] == 0 && vel_share(&kv) == 65536u && vw(kv, 1) == 32768u, "v0.24: return set, key held: layer 2 as at the start, no glide (%u)", kv.vel[3]);
                vplay(&kv, 64, 100, 1, OP1F_VOICE_ENDS, 0);
                CHECK((kv.vel[0] & 0x100u) && (kv.vel[3] & 0xffffu) == 301u, "v0.24: key let go: the place moves on its first block (%u)", kv.vel[3] & 0xffffu);
                unsigned last = vel_share(&kv); int mono = 1, n = 1;
                while ((kv.vel[3] & 0xffffu) < 65535u && n < 1000) { vplay(&kv, 64, 100, 1, 0, 0); const unsigned sh = vel_share(&kv); if (sh > last) mono = 0; last = sh; ++n; }
                CHECK(n == 218 && mono && vel_share(&kv) == 0u && vw(kv, 0) == 32768u && vw(kv, 1) == 0u, "v0.24: vel mix returns layer 2 -> layer 1 in 218 blocks (%d), always going down", n);
                vplay(&kv, 64, 100, 20, 0, 0);
                CHECK(vel_share(&kv) == 0u, "v0.24: the return over: stays on layer 1");
                vplay(&kv, 64, 64, 1, BEG | OP1F_VOICE_ENDS, 0); unsigned sh_h = 0;
                CHECK(kv.vel[0] == 0x141u && vel_share(&kv) < 65536u, "v0.24: a note begun and let go in one block: velocity 64 kept, key let go");
                while ((kv.vel[3] & 0xffffu) < 65535u) { if ((kv.vel[3] & 0xffffu) >= 32768u && !sh_h) sh_h = vel_share(&kv); vplay(&kv, 64, 64, 1, 0, 0); }
                CHECK(vel_share(&kv) == 32768u && sh_h == 32768u, "v0.24: velocity 64 (half): the share stays half on the way (%u)", sh_h);
                mores[0][vm(KP_MIX, VF_SPLIT)] = 80; vplay(&kv, 64, 72, 2, BEG, 0); const unsigned s0 = vel_share(&kv);
                vplay(&kv, 64, 72, 1, OP1F_VOICE_ENDS, 0); for (int i = 0; i < 300; ++i) vplay(&kv, 64, 72, 1, 0, 0);
                CHECK(vel_share(&kv) == 65536u - s0, "v0.24: a share s0 returns to 1 - s0 (%u -> %u)", s0, vel_share(&kv));
                mores[0][vm(KP_MIX, VF_SPLIT)] = 64;
                mores[0][vm(KP_MIX, VF_RET)] = 0;            // 0: off
                vplay(&kv, 64, 100, 2, BEG, 0); vplay(&kv, 64, 100, 1, OP1F_VOICE_ENDS, 0); vplay(&kv, 64, 100, 100, 0, 0);
                CHECK(kv.vel[3] == 0u && vel_share(&kv) == 65536u, "v0.24: return 0: no glide after key-up");
                std::vector<int> q1, q2;                      // and the sound: key-up with return 0 = the key held
                vplay(&kv, 64, 100, 20, BEG, &q1); { std::vector<int> t; vplay(&kv, 64, 100, 20, OP1F_VOICE_ENDS, &t); q1.insert(q1.end(), t.begin(), t.end()); }
                vplay(&kv, 64, 100, 20, BEG, &q2); { std::vector<int> t; vplay(&kv, 64, 100, 20, 0, &t); q2.insert(q2.end(), t.begin(), t.end()); }
                CHECK(q1 == q2, "v0.24: return 0: the sound after key-up as with the key held (to the sample)");
                mores[0][vm(KP_MIX, VF_RET)] = 1;            // 10 ms: 7 blocks
                vplay(&kv, 64, 100, 2, BEG, 0); vplay(&kv, 64, 100, 1, OP1F_VOICE_ENDS, 0); vplay(&kv, 64, 100, 5, 0, 0);
                const unsigned p6 = kv.vel[3] & 0xffffu; vplay(&kv, 64, 100, 1, 0, 0);
                CHECK(p6 < 65535u && (kv.vel[3] & 0xffffu) == 65535u, "v0.24: return 1 (10 ms): over in 7 blocks");
                mores[0][vm(KP_MIX, VF_RET)] = 127;          // 9.5 s: 6554 blocks
                vplay(&kv, 64, 100, 2, BEG, 0); vplay(&kv, 64, 100, 1, OP1F_VOICE_ENDS, 0); n = 1;
                while ((kv.vel[3] & 0xffffu) < 65535u && n < 9000) { vplay(&kv, 64, 100, 1, 0, 0); ++n; }
                CHECK(n == 6554, "v0.24: return 127: over in 6554 blocks (9.51 s) (%d)", n);
                mores[0][vm(KP_MIX, VF_RET)] = 64;           // a time turned to 0 during the return: stops where it is
                vplay(&kv, 64, 100, 2, BEG, 0); vplay(&kv, 64, 100, 1, OP1F_VOICE_ENDS, 0); vplay(&kv, 64, 100, 9, 0, 0);
                mores[0][vm(KP_MIX, VF_RET)] = 0; const unsigned ps = kv.vel[3]; vplay(&kv, 64, 100, 9, 0, 0);
                CHECK(kv.vel[3] == ps && ps == 3010u, "v0.24: return turned to 0 mid-way: stops there (%u)", ps);
                char tx[16]; int ok = 1, longest = 0;
                for (int r = 0; r < 128; ++r) { ret_text(tx, r); const int L = (int)strlen(tx); if (L > longest) longest = L; if (L > 4) ok = 0; }
                char a0[8], a1[8], a64[8], a80[8], a127[8]; ret_text(a0, 0); ret_text(a1, 1); ret_text(a64, 64); ret_text(a80, 90); ret_text(a127, 127);
                CHECK(ok && !strcmp(a0, "off") && !strcmp(a1, "10ms") && !strcmp(a64, ".32s") && !strcmp(a80, "1.3s") && !strcmp(a127, "9.5s"),
                      "v0.24: the time's text, 4 characters at most (%s %s %s %s %s, longest %d)", a0, a1, a64, a80, a127, longest);
            }
            mores[0][vm(KP_MIX, VF_RET)] = 0; mores[0][vm(KP_MIX, VF_GREY)] = 1;
            vplay(&kv, 64, 100, 2, BEG, 0);
            CHECK(vw(kv, 0) == 32768 && vw(kv, 1) == 0, "v0.23: way 2>1: a hard note plays layer 1");
            mores[0][vm(KP_MIX, VF_GREY)] = 0;
            vplay(&kv, 64, 100, 2, BEG, 0); mores[0][vm(KP_MIX, VF_SPLIT)] = 127; vplay(&kv, 64, 100, 3, 0, 0);
            CHECK(vw(kv, 1) == 32768, "v0.23: a value turned during the note changes nothing until the next note");
            mores[0][vm(KP_MIX, VF_SPLIT)] = 64;
            // keymap x vel mix: keymap says layer 2 only (c5), vel says layer 2 only: the keymap's own sound; vel says layer 1 only: silence
            mores[0][K] = 1; mores[0][vm(KP_MIX, VF_ON)] = 0; vplay(&kv, 72, 120, 40, BEG, &r1);
            mores[0][vm(KP_MIX, VF_ON)] = 1; vplay(&kv, 72, 120, 40, BEG, &r2);
            vplay(&kv, 72, 5, 40, BEG, &r3);
            double e3 = 0; for (int x : r3) e3 += fabs((double)x); e3 /= r3.size() * 2147483648.0;
            double e1 = 0; for (int x : r1) e1 += fabs((double)x); e1 /= r1.size() * 2147483648.0;
            CHECK(r1 == r2 && e1 > 1e-3 && e3 < 1e-4, "v0.23: keymap and vel mix multiply: both layer 2 = keymap alone, crossed = silent (mean |x| %g vs %g)", e1, e3);
            {   // v0.24: keymap x the return: keymap layer 2 only (c5), vel mix layer 2 returning to layer 1 (10 ms): silent after
                std::vector<int> a, c; mores[0][vm(KP_MIX, VF_RET)] = 1;
                vplay(&kv, 72, 120, 20, BEG, &a); vplay(&kv, 72, 120, 40, OP1F_VOICE_ENDS, &c);
                // the sound's change sample to sample (the coupling capacitor's DC tail, ~0.25 dB a block, left aside)
                double ea = 0, ec = 0; for (size_t i = 2; i < a.size(); ++i) ea += fabs((double)a[i] - (double)a[i - 2]);
                for (size_t i = c.size() - 20 * 256; i < c.size(); ++i) ec += fabs((double)c[i] - (double)c[i - 2]);
                ea /= a.size() * 2147483648.0; ec /= 20 * 256 * 2147483648.0;
                CHECK(ea > 1e-4 && ec < ea * 1e-3, "v0.24: keymap and the return multiply: keymap's layer 2 alone, then nothing once vel mix is back on layer 1 (sample-to-sample %g -> %g)", ea, ec);
                mores[0][vm(KP_MIX, VF_RET)] = 0;
            }
            vplay(&kv, 60, 64, 2, BEG, 0);
            CHECK(kv.keys[2] == 23170 && vw(kv, 0) == 23170, "v0.23: c4 at velocity 64: keymap half and vel half (product: a quarter each, -6 dB)");
            mores[0][K] = 0; mores[0][vm(KP_MIX, VF_ON)] = 0;
            // vel det: a signed amount at the top of the curve, added to OSC2 DETUNE
            mores[0][vm(KP_DET, VF_ON)] = 1; mores[0][vm(KP_DET, VF_GREY)] = 40; mores[0][vm(KP_DET, VF_XFADE)] = 0;
            vplay(&kv, 64, 100, 2, BEG, 0); const unsigned d_hi = (unsigned)vel_off(&kv, 0u); vplay(&kv, 64, 10, 2, BEG, 0); const unsigned d_lo = (unsigned)vel_off(&kv, 0u);
            mores[0][vm(KP_DET, VF_XFADE)] = 32; vplay(&kv, 64, 64, 2, BEG, 0); const int d_mid = vel_off(&kv, 0u);
            mores[0][vm(KP_DET, VF_GREY)] = -40; vplay(&kv, 64, 64, 2, BEG, 0); const int d_neg = vel_off(&kv, 0u);
            {   // v0.24: vel det's return: back to the knob's own value (the offset to 0), negative too
                mores[0][vm(KP_DET, VF_RET)] = 30;          // IL_RET_INC[30] 1940: 34 blocks
                vplay(&kv, 64, 64, 1, OP1F_VOICE_ENDS, 0); int n = 1, mono = 1, last = vel_off(&kv, 0u), half = 99;
                while ((kv.vel[3] >> 16) < 65535u && n < 100) { vplay(&kv, 64, 64, 1, 0, 0); const int o = vel_off(&kv, 0u); if (o < last) mono = 0; last = o; if (n == 17) half = o; ++n; }
                CHECK(n == 34 && mono && vel_off(&kv, 0u) == 0 && half >= -11 && half <= -9 && (kv.vel[3] & 0xffffu) == 0u, "v0.24: vel det -20 returns to 0 in 34 blocks, about -10 half way, vel mix's place untouched (%d %d)", n, half);
                mores[0][vm(KP_DET, VF_RET)] = 0;
            }
            CHECK(d_hi == 40 && d_lo == 0 && d_mid == 20 && d_neg == -20, "v0.23: vel det: +40 over the split, 0 under, +20 / -20 in the fade's middle (%u %u %d %d)", d_hi, d_lo, d_mid, d_neg);
            mores[0][vm(KP_DET, VF_GREY)] = 40; mores[0][vm(KP_DET, VF_XFADE)] = 0;
            const int det_was = params[0][P_DETUNE]; params[0][P_DETUNE] = 0;
            vplay(&kv, 64, 100, 40, BEG, &r1); mores[0][vm(KP_DET, VF_ON)] = 0; vplay(&kv, 64, 100, 40, BEG, &r2);
            params[0][P_DETUNE] = 40; vplay(&kv, 64, 100, 40, BEG, &r3); params[0][P_DETUNE] = det_was;
            CHECK(r1 != r2 && r1 == r3, "v0.23: vel det +40 at velocity 100 changes the sound (as OSC2 DETUNE 40 from 0)");
            mores[0][vm(KP_DET, VF_ON)] = 1; mores[0][vm(KP_DET, VF_GREY)] = -99; params[0][P_DETUNE] = 0;
            vplay(&kv, 64, 100, 40, BEG, &r1); mores[0][vm(KP_DET, VF_ON)] = 0; vplay(&kv, 64, 100, 40, BEG, &r2); params[0][P_DETUNE] = det_was;
            CHECK(r1 == r2, "v0.23: vel det held at OSC2 DETUNE 0 (no negative detune)");
            // vel mod: added to the modulation's amount
            mores[0][vm(KP_MOD, VF_ON)] = 1; mores[0][vm(KP_MOD, VF_GREY)] = 50; mores[0][vm(KP_MOD, VF_XFADE)] = 0;
            const int mod_was = mores[0][M_MOD]; mores[0][M_MOD] = 0;
            vplay(&kv, 64, 127, 40, BEG, &r1); const int m_off = vel_off(&kv, 1u);
            {   // v0.24: vel mod's return to the knob's amount, and the sound once it is over: the knob's own
                std::vector<int> a, c; mores[0][vm(KP_MOD, VF_RET)] = 10;   // IL_RET_INC[10] 6134: 11 blocks
                vplay(&kv, 64, 127, 40, BEG, 0); vplay(&kv, 64, 127, 1, OP1F_VOICE_ENDS, 0); vplay(&kv, 64, 127, 10, 0, 0);
                const int end = vel_off(&kv, 1u);
                vplay(&kv, 64, 127, 1, 0, 0); const int over = vel_off(&kv, 1u);
                CHECK(end > 0 && over == 0 && kv.vel[4] == 65535u, "v0.24: vel mod +50 returns to 0 in 11 blocks (%d then %d)", end, over);
                mores[0][vm(KP_MOD, VF_RET)] = 0;
            }
            mores[0][vm(KP_MOD, VF_ON)] = 0; vplay(&kv, 64, 127, 40, BEG, &r2);
            mores[0][M_MOD] = 50; vplay(&kv, 64, 127, 40, BEG, &r3); mores[0][M_MOD] = mod_was;
            CHECK(m_off == 50 && r1 != r2 && r1 == r3, "v0.23: vel mod +50 at velocity 127 = the modulation at 50 (offset %d)", m_off);
            // layer 2 empty: vel det / vel mod still work, vel mix does nothing
            const unsigned k2b = lay_frames[1]; lay_frames[1] = 0;
            mores[0][vm(KP_MOD, VF_ON)] = 0; mores[0][vm(KP_DET, VF_ON)] = 1; mores[0][vm(KP_DET, VF_GREY)] = 40; params[0][P_DETUNE] = 0;
            vplay(&kv, 64, 100, 40, BEG, &r1); mores[0][vm(KP_DET, VF_ON)] = 0; vplay(&kv, 64, 100, 40, BEG, &r2);
            mores[0][vm(KP_MIX, VF_ON)] = 1; vplay(&kv, 64, 100, 40, BEG, &r3); mores[0][vm(KP_MIX, VF_ON)] = 0; params[0][P_DETUNE] = det_was;
            CHECK(r1 != r2 && r3 == r2, "v0.23: layer 2 empty: vel det changes the sound, vel mix nothing");
            lay_frames[1] = k2b;
            // a sound of v0.22 (41 values) with the vel values in memory on: no effect
            mores[0][vm(KP_DET, VF_ON)] = 1; take(MORES_V21, &r1); mores[0][vm(KP_DET, VF_ON)] = 0; take(MORES_V21, &r2);
            CHECK(r1 == r2, "v0.23: a sound without the vel values: no vel pages");
            for (unsigned i = 0; i < 15u; ++i) mores[0][M_VEL + i] = IL_MORE_START[M_VEL + i];
            // the lit velocity, and the log's lowest / highest
            mores[0][vm(KP_MIX, VF_ON)] = 1; kv.vel[0] = 0;
            vplay(&kv, 64, 90, 1, BEG, 0);
            CHECK(lit_vel[0][0] == 91, "v0.23: the held note's velocity for the bar (%u)", (unsigned)lit_vel[0][0]);
            loop_view = VIEW_VEL; frame(); ppm("page_vel_mix_lit.ppm");
            vplay(&kv, 64, 90, 1, OP1F_VOICE_ENDS, 0);
            CHECK(lit_vel[0][0] == 0, "v0.23: key let go: the velocity no longer marked");
            vel_reset = 1; vplay(&kv, 64, 23, 1, BEG, 0); vplay(&kv, 64, 117, 1, BEG, 0); vplay(&kv, 64, 60, 1, BEG, 0);
            CHECK(vel_lo == 23 && vel_hi == 117, "v0.23: lowest / highest velocity since the last line (%u %u)", vel_lo, vel_hi);
            for (int i = 0; i < 601; ++i) frame();
            CHECK(vel_reset == 1 && vel_said_notes == vel_notes, "v0.23: the line said, the next period starts afresh");
            vplay(&kv, 64, 60, 1, OP1F_VOICE_ENDS, 0);
            // pages: det / mod with layer 2 empty show the bar; the heading
            mores[0][vm(KP_DET, VF_ON)] = 1; mores[0][vm(KP_DET, VF_GREY)] = 30; mores[0][vm(KP_DET, VF_RET)] = 1; frame(); ppm("page_vel_det_on.ppm");
            CHECK(fb[KEYS_Y + 5][KB_X + vx(64)] == (unsigned short)KNOB_COLOUR[0], "v0.23: vel det: the split marked on the bar (v0.30: the strip 343 px)");
            { const unsigned k2 = lay_frames[1]; lay_frames[1] = 0; frame(); ppm("page_vel_det_empty2.ppm");
              CHECK(fb[KEYS_Y + 5][KB_X + vx(64)] == (unsigned short)KNOB_COLOUR[0], "v0.23: vel det with layer 2 empty: the bar is shown");
              mores[0][vm(KP_MIX, VF_ON)] = 1; frame(); ppm("page_vel_mix_empty2.ppm"); lay_frames[1] = k2; }
            mores[0][vm(KP_MOD, VF_ON)] = 1; mores[0][vm(KP_MOD, VF_GREY)] = -60; frame(); ppm("page_vel_mod_on.ppm");
            int tabs = 0; for (int y = 144; y < 153; ++y) for (int x = 16; x < 110; ++x) tabs += fb[y][x] != 0;
            CHECK(tabs > 50, "v0.23: the pages' heading drawn (%d px)", tabs);
            loop_view = VIEW_KEYMAP; frame(); ppm("page_keys_v023.ppm");
            for (unsigned i = 0; i < 15u; ++i) mores[0][M_VEL + i] = IL_MORE_START[M_VEL + i];
            memset((void*)lit_vel, 0, sizeof lit_vel); mores[0][K] = 1; frame();
        }
        // the page when layer 2 is empty, and back to the main view
        { const unsigned k2 = lay_frames[1]; lay_frames[1] = 0; frame(); ppm("page_keys_empty2.ppm"); lay_frames[1] = k2; }
        loop_view = VIEW_NONE; frame(); ppm("page_main_keys_on.ppm");
        mores[0][M_KEYS] = 0; frame(); ppm("page_main_keys_off.ppm");
    }
    {   // v0.25: fwdbwd's turn crossfade drawn in LOOP (a tent of half the pane's height at each turn), none at fade 0
        auto count = [](unsigned short c) { int n = 0; for (int y = WAVE1_Y; y < WAVE1_Y + WAVE_H; ++y) for (int x = WAVE_X; x < WAVE_X + WAVE_W; ++x) if (fb[y][x] == c) ++n; return n; };
        loop_view = VIEW_EDIT; drop_target = 0;
        mores[0][mi(0, F_LOOP)] = 1; mores[0][mi(0, F_LSTART)] = 0; mores[0][mi(0, F_LSTART) + 1] = 200; mores[0][mi(0, F_LEND)] = 3; mores[0][mi(0, F_LEND) + 1] = 231;
        mores[0][vi(0, V_MODE)] = 2; mores[0][M_FADE] = 0; frame(); const int f0 = count((unsigned short)FADE_FILL);
        mores[0][M_FADE] = 40; frame(); const int f40 = count((unsigned short)FADE_FILL); ppm("page_loop_fwdbwd.ppm");
        int top = WAVE1_Y + WAVE_H; for (int y = WAVE1_Y; y < WAVE1_Y + WAVE_H; ++y) for (int x = WAVE_X; x < WAVE_X + WAVE_W; ++x) if (fb[y][x] == (unsigned short)FADE_FILL && y < top) top = y;
        CHECK(f0 == 0 && f40 > 0 && top >= WAVE1_Y + WAVE_H / 2 - 3, "v0.25 EDIT: fwdbwd fade 40 %% shades its turns (%d px, highest row %d of %d..%d: half the pane), fade 0 none", f40, top, WAVE1_Y, WAVE1_Y + WAVE_H);
        mores[0][vi(0, V_MODE)] = 0; frame(); const int fw = count((unsigned short)FADE_FILL);
        CHECK(fw > 0, "v0.25 LOOP: the same fade in FWD still drawn as before (%d px)", fw);
        mores[0][vi(0, V_MODE)] = 2;
        turn(3, 1024, 1); turn(3, -1024, 1); frame(1); ppm("page_loop_fwdbwd_zoom_end.ppm");
        CHECK(count((unsigned short)FADE_FILL) > 0 && pos_of(mores[0], 0, F_LEND) == 999u, "v0.25 LOOP zoomed at the loop end (no snap: shift): the turn's tent shown");
        IlLayer L; L.frames = lay_frames[0]; spans_of(mores[0], (u32)MORES, 0, lay_frames[0], &L); L.mode = IL_PPF; L.fade = 40;
        CHECK(il_pp_len(&L, 0) == 160u && il_pp_len(&L, 1) == 160u && il_xf_len(&L) == 0u, "v0.25: fade 40 %% of an 800-frame loop: 160 frames each side of each turn (il_pp_len %u / %u)", il_pp_len(&L, 0), il_pp_len(&L, 1));
        L.fade = 100; CHECK(il_pp_len(&L, 0) == 200u && il_pp_len(&L, 1) == 267u, "v0.25: fade 100 %%: half the loop each turn (400), held to the frames outside the loop: %u before it, %u after it", il_pp_len(&L, 0), il_pp_len(&L, 1));
        loop_view = VIEW_SOUND; frame(); ppm("page_fades_fwdbwd.ppm"); loop_view = VIEW_EDIT;
        mores[0][M_FADE] = 0; mores[0][vi(0, V_MODE)] = 0; mores[0][mi(0, F_LOOP)] = 0; loop_view = VIEW_NONE; frame();
    }
    {   // v0.30 (Krikor): VEL L D M right of the keyboard (6x9), the velocity bar under VEL, the return dots; no "off"; DROP 6x9
        loop_view = VIEW_NONE; for (int i = (int)M_VEL; i < (int)MORES; ++i) mores[0][i] = IL_MORE_START[i];
        for (int k = 0; k < 8; ++k) lit_vel[0][k] = 0;
        auto cnt = [](int x0, int y0, int w, int h, unsigned c) { int n = 0; for (int y = y0; y < y0 + h; ++y) for (int x = x0; x < x0 + w; ++x) if (fb[y][x] == (unsigned short)c) ++n; return n; };
        const int lx = KB_X + KBW + 8, ly = KEYS_Y + 1;
        frame(); ppm("page_v30_vel_none.ppm");
        const int g0 = cnt(lx, ly, 20, 9, VL_OFF), w0 = cnt(lx, ly, 60, 11, WHITE), off = cnt(KB_X + 392, KEYS_Y, 30, 11, GREY);
        CHECK(g0 > 25 && w0 == 0 && off == 0 && KBW == 343, "v0.30: no vel page on: VEL grey (%d px), nothing white (%d), no \"off\" (%d), keyboard %d px", g0, w0, off, (int)KBW);
        mores[0][vm(KP_MIX, VF_ON)] = 1; mores[0][vm(KP_MIX, VF_RET)] = 10; frame(); ppm("page_v30_vel_mix_ret.ppm");
        const int vw = cnt(lx, ly, 20, 9, WHITE), lc = cnt(lx + 27, ly, 6, 9, VL_C[0]), dot = cnt(lx + 34, ly, 2, 2, VL_C[0]), dg = cnt(lx + 38, ly, 6, 9, VL_OFF);
        CHECK(vw > 25 && lc > 10 && dot == 4 && dg > 10, "v0.30: vel mix on, its return set: VEL white (%d), L lilac (%d), its dot (%d), D grey (%d)", vw, lc, dot, dg);
        mores[0][vm(KP_MIX, VF_RET)] = 0; mores[0][vm(KP_DET, VF_ON)] = 1; mores[0][vm(KP_MOD, VF_ON)] = 1; frame();
        const int dot0 = cnt(lx + 34, ly, 2, 2, VL_C[0]), dc = cnt(lx + 38, ly, 6, 9, VL_C[1]), mc = cnt(lx + 49, ly, 6, 9, VL_C[2]);
        CHECK(dot0 == 0 && dc > 10 && mc > 10, "v0.30: no return: no dot (%d); D osc 2 lilac (%d), M red (%d)", dot0, dc, mc);
        lit_vel[0][2] = 128; frame(); const int b127 = cnt(lx, KEYS_Y + 10, 20, 1, WHITE);
        lit_vel[0][2] = 1; frame(); const int b0 = cnt(lx, KEYS_Y + 10, 20, 1, WHITE);
        lit_vel[0][2] = 64; frame(); const int b63 = cnt(lx, KEYS_Y + 10, 20, 1, WHITE); ppm("page_v30_vel_bar.ppm");
        lit_vel[0][2] = 0; frame(); const int bn = cnt(lx, KEYS_Y + 10, 20, 1, WHITE);
        for (int i = (int)M_VEL; i < (int)MORES; ++i) mores[0][i] = IL_MORE_START[i];
        lit_vel[0][2] = 128; frame(); const int bo = cnt(lx, KEYS_Y + 10, 20, 1, WHITE); lit_vel[0][2] = 0;
        CHECK(b127 == 20 && b0 == 1 && b63 == 10 && bn == 0 && bo == 0, "v0.30: the bar under VEL: velocity 127 %d px, 0 %d, 63 %d, key let go %d, no vel page on %d", b127, b0, b63, bn, bo);
        const unsigned keepd = drop_target;
        if (lay_frames[1]) {                                   // DROP upright under the drop layer's 10x11 box
            drop_target = 1; frame(); ppm("page_v30_drop2.ppm");
            const int box = cnt(3, WAVE2_Y, 10, 11, WHITE) + cnt(3, WAVE2_Y, 10, 11, ZONE2_TEXT), up = cnt(3, WAVE2_Y + 13, 9, 27, WHITE), past = cnt(0, WAVE2_Y + 41, 16, 20, WHITE);
            CHECK(box > 60 && up > 60 && past == 0, "v0.30: layer 2 the drop layer: its 10x11 box (%d px), DROP upright under it (%d px), nothing below (%d)", box, up, past);
        } else CHECK(0, "v0.30: layer 2 should hold a sample here");
        {   const unsigned keep2 = lay_frames[1]; lay_frames[1] = 0; drop_target = 1; frame(); ppm("page_v30_2drop.ppm");   // "2 DROP" left of the keyboard
            const int box = cnt(3, KEYS_Y, 10, 11, WHITE), dr = cnt(15, KEYS_Y + 1, 27, 9, WHITE), gap = cnt(42, KEYS_Y, 2, 11, WHITE);
            CHECK(box > 60 && dr > 60 && gap == 0, "v0.30: layer 2 empty, the drop layer: \"2\" in a 10x11 box (%d px), DROP x 15-41 (%d px), clear before the keyboard (%d)", box, dr, gap);
            lay_frames[1] = keep2; }
        drop_target = keepd; frame();
    }
    {   // v0.31 (Krikor): the modulation at 0 reads "0", AUTO PAN (v0.33: WIDTH) at 0 still "off" (v0.33: MAIN with shift)
        loop_view = VIEW_NONE; mores[0][M_MOD] = 0; mores[0][M_PAN] = 0; frame(1);
        const int z = val_t[0][0] == '0' && val_t[0][1] == 0, po = val_t[2][0] == 'o' && val_t[2][1] == 'f' && val_t[2][2] == 'f' && val_t[2][3] == 0; ppm("page_v31_advanced_mod0.ppm");
        mores[0][M_MOD] = 40; frame(1); const int f = val_t[0][0] == '4' && val_t[0][1] == '0' && val_t[0][2] == 0;
        CHECK(z && po && f, "v0.31: MAIN with shift: MOD amount at 0 reads \"%s\" (40: \"%s\"), WIDTH at 0 \"%s\"", z ? "0" : "?", f ? "40" : "?", po ? "off" : "?");
        mores[0][M_MOD] = 0; frame();
    }
    {   // v0.33: on every page a red click picks the drop layer, shift + red click arms the erase; the page stays
        int ok = 1;
        for (int v = 0; v < (int)VIEWS; ++v) { loop_view = v; const u32 d0 = drop_target;
            if (click(CLICK_RED) != 1 || drop_target != (d0 ^ 1u) || loop_view != v) ok = 0;
            click(CLICK_RED); erase_armed = 0; if (click(CLICK_RED, 1) != 1 || loop_view != v) ok = 0; frame(); if (!erase_armed) ok = 0; erase_armed = 0; }
        loop_view = VIEW_NONE; frame();
        CHECK(ok, "v0.33: red click (drop layer) and shift + red click (erase armed) on all six pages, each page kept");
        // every page's help line fits the band (80 characters at most), drawn in the help band only
        int fit = 1; char seen[8][96];
        for (int v = 0; v < (int)VIEWS; ++v) for (int sh = 0; sh < 2; ++sh) { loop_view = v; frame(sh);
            int x0 = 480, x1 = -1; for (int y = HELP_Y; y < HELP_Y + 7; ++y) for (int x = 0; x < 480; ++x) if (fb[y][x] == (unsigned short)GREY) { if (x < x0) x0 = x; if (x > x1) x1 = x; }
            if (x1 < 0 || x0 < 0 || x1 > 479 || (x0 == 0 && x1 == 479)) fit = 0; (void)seen; }   // v0.35: over 80 characters it is cut at both edges
        loop_view = VIEW_NONE; frame();
        CHECK(fit, "v0.33: each page's help line drawn inside the screen (both with and without shift)");
    }
    printf("%s (%d failed)\n", fails ? "FAILED" : "all passed", fails);
    return fails != 0;
}
