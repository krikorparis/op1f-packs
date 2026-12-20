// glue_test.cpp: the card's functions (gristle.cpp) on a computer, with stand-ins for the base: the values reach the
// sound, shift + a knob sets the more values on the page and nowhere else, and the page paints what it should.
// Writes page previews (PNG, through glue_png.py) of the frames it checks.
//   g++ -std=gnu++11 -DOP1F_HOST -I<open-field>/module -include glue_prelude.h glue_test.cpp -o glue_test && ./glue_test
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#include <math.h>
#include <string>
// v0.1.6: the live input's words, here (the unit's are at OS 1.7.3's places)
static int test_input[128];
static volatile unsigned test_kind = 0;
static volatile unsigned char test_headset = 0;
#define GZ_INPUT_BLOCK ((const int*)test_input)
#define GZ_INPUT_KIND test_kind
#define GZ_HEADSET test_headset
#include "gristle.cpp"

// ---- stand-ins for the base
static int knob[4] = { 3600, 600, 700, 1000 };              // speed (blue), depth (ochre), bias (grey), mix (red); v0.1.3: 0..1000
static int more_v[10] = { 2, 0, 53, 500, 0, 2, 0, 0, 0, 0 };   // wave, mode, shape (unused), drive; v0.1.4 lock, division, group, phase; v0.1.6 wide, input
static const int more_hi[10] = { 3, 1, 100, 1000, 1, 6, 2, 3, 1, 2 };
static unsigned short fb[224][480];
static std::string said;                                   // what the page painted, as text
static unsigned last_band, last_edge, last_bolt;           // the flag's colours in the last frame
static int bolt_rows, edge_rows, bolt_x_min = 999, bolt_x_max = -999, rows_moved;   // v0.2 / v0.1.2: the fold
static int row_x[GPP_BOLT_H];                              // where each bolt row was painted
static int lines, lines_ever;                              // lines painted this frame / ever (v0.1.2: none)
static unsigned band_fill;
static int bar_boxes;                                      // the bar's lines painted in the last frame                                 // v0.1.4: the band's fill (its outline is last_band)
static Op1fTapeNow tape = { 32, 0, 0, 0, 0, 0, 0, 0 };     // v0.1.4: the tape, as op1f_tape_now answers
static int tape_asked;
extern "C" int op1f_tape_now(Op1fTapeNow* now) { ++tape_asked; *now = tape; return 0; }

static unsigned short (*cv)[480] = fb;                     // v0.1.5: the canvas a helper paints into (the frame's)
static void at_canvas(void* canvas) { cv = canvas ? (unsigned short (*)[480])canvas : fb; }
static void put(int x, int y, unsigned c) { if (x >= 0 && x < 480 && y >= 0 && y < 224) cv[y][x] = (unsigned short)c; }
static unsigned mixpx(unsigned p, unsigned c, int wgt) {
    int pr = p >> 11, pg = (p >> 5) & 63, pb = p & 31, cr = c >> 11, cg = (c >> 5) & 63, cb = c & 31;
    pr += ((cr - pr) * wgt) >> 8; pg += ((cg - pg) * wgt) >> 8; pb += ((cb - pb) * wgt) >> 8;
    return (unsigned)((pr << 11) | (pg << 5) | pb);
}
extern "C" void op1f_log(int, const char*, int, const char* format, ...) {
    va_list a; va_start(a, format); printf("     log: "); vprintf(format, a); printf("\n"); va_end(a);
}
extern "C" void op1f_paint_box(void* canvas, int x, int y, int w, int h, unsigned colour) {
    at_canvas(canvas);
    if (y == GPP_LOW_VALUE_Y + GPP_NUM_DY && w == GPP_BAR_W && h == GPP_NUM_H) ++bar_boxes;   // v0.1.7: MIX's upright lines
    if (y == GPP_FLAG_Y + GPP_BAND_Y0 && x == GPP_FLAG_X) {
        if (w == GPP_FLAG_S && h == GPP_BAND_Y1 - GPP_BAND_Y0) band_fill = colour; else last_band = colour;
    }
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) put(x + i, y + j, colour);
}
extern "C" void op1f_paint_mask(void* canvas, int x, int y, int w, int h, const unsigned char* cover, int stride, unsigned colour) {
    at_canvas(canvas);
    if (cover >= GPP_EDGE && cover < GPP_EDGE + GPP_EDGE_W * GPP_EDGE_H) { last_edge = colour; ++edge_rows; }
    if (cover >= GPP_BOLT && cover < GPP_BOLT + GPP_BOLT_W * GPP_BOLT_H) {
        int r = (int)(cover - GPP_BOLT) / GPP_BOLT_W;
        last_bolt = colour; ++bolt_rows; row_x[r] = x;
        if (x != GPP_FLAG_X + GPP_BOLT_X) ++rows_moved;
        for (int i = 0; i < w; ++i) if (cover[i] > 128) { if (x + i < bolt_x_min) bolt_x_min = x + i; if (x + i > bolt_x_max) bolt_x_max = x + i; }
    }
    for (int i = 0; i < (int)(sizeof(GPP_GLYPH) / sizeof(GPP_GLYPH[0])); ++i) if (GPP_GLYPH[i].cover == cover) said += GPP_GLYPH_CHARS[i];
    for (int i = 0; i < (int)(sizeof(GPP_MGLYPH) / sizeof(GPP_MGLYPH[0])); ++i) if (GPP_MGLYPH[i].cover == cover) said += GPP_MGLYPH_CHARS[i];
    static const char* const WD[] = { "RATE", "DEPTH", "BIAS", "MIX", "MODE", "DRIVE", "SYNC", "PHASE RST" };
    static_assert(sizeof(WD) / sizeof(WD[0]) == GPW_COUNT, "the test's words are the page's");
    for (int i = 0; i < GPW_COUNT; ++i) if (GPP_WORD[i].cover == cover) { said += " <"; said += WD[i]; said += "> "; }
    static const char* const TG[] = { "WIDE", "INPUT", "IN+SIG" };   // v0.1.6: the tags and icons
    static_assert(sizeof(TG) / sizeof(TG[0]) == GPT_COUNT, "the test's tags are the page's");
    for (int i = 0; i < GPT_COUNT; ++i) if (GPP_TAG[i].cover == cover) { said += " {"; said += TG[i]; said += "} "; }
    static const char* const IC[] = { "mic", "headset", "line", "closed" };
    for (int i = 0; i < GPI_COUNT; ++i) if (GPP_ICON_PIC[i] == cover) { said += " ("; said += IC[i]; said += (colour == RED ? " red" : ""); said += ") "; }
    static const char* const WV[] = { "RISE", "FALL", "TRI", "SQUARE" };
    for (int i = 0; i < 4; ++i) if (GPP_WAVE[i] == cover) { said += " ["; said += WV[i]; said += "] "; if (x < 148 && x + w > 148) said += " !logo-over-flag! "; }
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) {
        int cvr = cover[j * stride + i]; if (!cvr) continue;
        int xx = x + i, yy = y + j; if (xx < 0 || xx >= 480 || yy < 0 || yy >= 224) continue;
        ::cv[yy][xx] = (unsigned short)mixpx(::cv[yy][xx], colour, cvr + (cvr >> 7));
    }
}
extern "C" void op1f_paint_line(void* canvas, int x0, int y0, int x1, int y1, int width, unsigned colour) {
    at_canvas(canvas); ++lines; ++lines_ever;
    int n = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0);
    for (int i = 0; i <= n; ++i) {
        int x = x0 + (n ? (x1 - x0) * i / n : 0), y = y0 + (n ? (y1 - y0) * i / n : 0);
        for (int a = 0; a < width; ++a) for (int b = 0; b < width; ++b) put(x - width / 2 + a, y - width / 2 + b, colour);
    }
}
// v0.1.5: base 33's held page and level 5's stand-in
static int hold_asks, hold_redraws, stand_ins;
extern "C" int op1f_page_hold(const Op1fCard*, unsigned redraw) { ++hold_asks; if (redraw) ++hold_redraws; return 1; }
extern "C" int op1f_page_stand_in(const Op1fCard*, unsigned ask, void* document) { ++stand_ins; return ask == 0 && document == 0; }
extern "C" const unsigned op1f_hold_1 = 1;
extern "C" int op1f_param_heard(const Op1fCard*, unsigned, unsigned, unsigned index, int* out) { *out = knob[index]; return 0; }
extern "C" int op1f_param_get(const Op1fCard*, unsigned, unsigned, unsigned index, int* out) { *out = knob[index]; return 0; }
extern "C" int op1f_param_set(const Op1fCard*, unsigned, unsigned, unsigned index, int value) { knob[index] = value; return 0; }
extern "C" int op1f_more_get(const Op1fCard*, unsigned, unsigned, unsigned index, int* out) { *out = more_v[index]; return 0; }
extern "C" int op1f_more_heard(const Op1fCard*, unsigned, unsigned, unsigned index, int* out) { *out = more_v[index]; return 0; }
extern "C" int op1f_more_set(const Op1fCard*, unsigned, unsigned, unsigned index, int value) {
    more_v[index] = value < 0 ? 0 : value > more_hi[index] ? more_hi[index] : value; return 0;
}
static Op1fAsk asks[2];
extern "C" const Op1fCard op1f_card_gristle = { 0x44524143, 64, 10, 1, "gristle", gristle_frame, 0, 0, gristle_input, 0, 0, asks, 2 };

static int fails = 0, passes = 0;
#define CHECK(c, ...) do { int ok_ = (c); printf("  [%s] ", ok_ ? "PASS" : "FAIL"); printf(__VA_ARGS__); printf("\n"); if (ok_) ++passes; else ++fails; } while (0)

// ---- helpers
static int left[64], right_[64];
static int state_mem[64];
static int more_block[10];
static unsigned block_period = 60211200u, block_playing = 0;   // v0.1.4: 120 BPM, the tape stopped
static void run_block(unsigned place, int fresh, double amp, int with_more = 1, unsigned more_count = 10) {
    static long ph = 0;
    for (int i = 0; i < 64; ++i) { left[i] = right_[i] = (int)lrint(amp * sin(ph * 0.05) * 2147483647.0); ++ph; }
    for (int i = 0; i < 10; ++i) more_block[i] = more_v[i];
    Op1fEffectBlockMore m; memset(&m, 0, sizeof m);
    Op1fEffectBlock& b = m.block;
    b.bytes = with_more ? sizeof m : sizeof b; b.place = place; b.frames = 64; b.left = left; b.right = right_; b.values = knob;
    b.on = 1; b.fresh = fresh; b.state = state_mem; b.period = block_period; b.playing = block_playing;
    m.more = more_block; m.more_count = more_count;
    gristle_process(&b);
}
static int click(unsigned key, unsigned shift) {
    Op1fInput e; memset(&e, 0, sizeof e);
    e.bytes = sizeof e; e.what = shift ? OP1F_DOWN_SHIFT : OP1F_DOWN; e.key = key; e.shift = shift; e.mine = 1;
    return gristle_input(&e);
}
static unsigned now_ms = 1000;
static void frame(unsigned shift, unsigned where, unsigned how, unsigned step_ms = 16) {
    memset(fb, 0, sizeof fb); said.clear();
    bolt_rows = edge_rows = rows_moved = 0; bolt_x_min = 999; bolt_x_max = -999;
    lines = 0; bar_boxes = 0;
    now_ms += step_ms;
    gristle_shown(where, how);
    Op1fFrame f; memset(&f, 0, sizeof f);
    f.bytes = sizeof f; f.page = &op1f_card_gristle; f.canvas = fb; f.shift = shift; f.ms = now_ms;
    gristle_frame(&f);
}
static void turn(unsigned key, int amount, unsigned shift) {
    Op1fInput e; memset(&e, 0, sizeof e);
    e.bytes = sizeof e; e.what = OP1F_TURN; e.key = key; e.turn = amount; e.shift = shift; e.mine = 1;
    int took = gristle_input(&e);
    (void)took;
}
static void save(const char* name) {                       // raw RGB565 for glue_png.py
    FILE* f = fopen(name, "wb"); fwrite(fb, 2, 480 * 224, f); fclose(f);
}


// ---- v0.1.5: the held page. The base's two pictures, held frames and whole ones, random changes to everything the
// page shows; each frame's picture is checked pixel by pixel against the same frame painted whole on black.
static unsigned short pics[2][224][480], whole[224][480];
static unsigned held_rng = 99;
static unsigned hrnd(unsigned n) { held_rng = held_rng * 1664525u + 1013904223u; return (unsigned)(((unsigned long long)(held_rng >> 8) * n) >> 24); }
struct PageStatics {                                       // what a frame function changes, kept to paint the same frame twice
    __typeof__(flag) f; __typeof__(pictures) p; int peak[PLACES], clip[PLACES], ls, sis; __typeof__(page) pg; u32 st;
};
static void keep(PageStatics* k) {
    k->f = flag; memcpy(&k->p, &pictures, sizeof pictures); for (int i = 0; i < PLACES; ++i) { k->peak[i] = lamp_peak[i]; k->clip[i] = lamp_clip[i]; }
    k->ls = lock_shown; k->sis = stand_in_set; k->pg = page; k->st = started;
}
static void back(const PageStatics* k) {
    flag = k->f; memcpy(&pictures, &k->p, sizeof pictures); for (int i = 0; i < PLACES; ++i) { lamp_peak[i] = k->peak[i]; lamp_clip[i] = k->clip[i]; }
    lock_shown = k->ls; stand_in_set = k->sis; page = k->pg; started = k->st;
}
static void held_frame(void* canvas, unsigned shift, unsigned how, unsigned held, unsigned pic) {
    gristle_shown(0, how);
    Op1fFrameHeld f; memset(&f, 0, sizeof f);
    f.frame.bytes = sizeof f; f.frame.page = &op1f_card_gristle; f.frame.canvas = canvas; f.frame.shift = shift;
    f.frame.ms = now_ms; f.held = held; f.picture = pic;
    gristle_frame(&f.frame);
}
static void held_test() {
    int frames = 0, held_n = 0, bad = 0, first_bad = -1, asked_before = hold_asks;
    unsigned shift = 0, how = OP1F_SHOWN_UP; int force = 3;
    memset(pics, 0, sizeof pics);
    for (int n = 0; n < 6000; ++n) {
        // the changes: rare knob moves (now and then every frame for a while), more values, shift, the LFO's LED,
        // clipping, switched off, the division that plays
        int busy = (n / 200) % 3 == 1;
        if (busy || hrnd(40) == 0) knob[hrnd(4)] = (int)hrnd(1001) * (hrnd(2) ? 1 : 8);
        if (hrnd(60) == 0) { int i = (int)hrnd(10); more_v[i] = (int)hrnd((unsigned)more_hi[i] + 1); }
        if (hrnd(90) == 0) shift = !shift;
        if (hrnd(150) == 0) how = hrnd(4) ? OP1F_SHOWN_UP : (OP1F_SHOWN_UP | OP1F_SHOWN_OFF);
        lamp_led[0] = (n / (3 + (int)(knob[0] >> 9))) & 1;
        if (hrnd(25) == 0) lamp_clip[0] = 1 + (int)hrnd(9);
        if (hrnd(30) == 0) lamp_div[0] = (int)hrnd(8) - 1;
        if (hrnd(300) == 0) force = 3;                     // the base draws whole (a popup, a notice, the page anew)
        unsigned pic = (unsigned)n & 1u, held = force > 0 ? 0u : 1u;
        if (force > 0) --force;
        now_ms += 16;
        PageStatics k; keep(&k);
        memset(whole, 0, sizeof whole);
        held_frame(whole, shift, how, 0, pic);             // the same frame, whole
        back(&k);
        if (!held) memset(pics[pic], 0, sizeof pics[pic]);
        held_frame(pics[pic], shift, how, held, pic);
        ++frames; if (held) ++held_n;
        if (memcmp(whole, pics[pic], sizeof whole) != 0) { ++bad; if (first_bad < 0) first_bad = n; }
    }
    CHECK(bad == 0, "held page: %d frames (%d held), each the same pixels as the frame painted whole (%d differ, first %d)",
          frames, held_n, bad, first_bad);
    CHECK(hold_asks - asked_before == 2 * frames, "held page: the hold asked in every frame (%d)", hold_asks - asked_before);
    CHECK(stand_ins >= 1, "held page: the base's plain page asked as the stand-in (%d)", stand_ins);
}

int main() {
    printf("gristle glue test\n");
    // ---- the sound through the card
    run_block(0, 1, 0.3);
    GzState* s = (GzState*)state_mem;
    CHECK(s->magic == (gz_u32)GZ_MAGIC, "process: the state is started on a fresh block");
    int moved = 0; for (int i = 0; i < 64; ++i) moved |= left[i];
    CHECK(moved != 0, "process: the block comes out with sound");
    { int z[64] = { 0 }; Op1fEffectBlock b; memset(&b, 0, sizeof b); b.bytes = sizeof b; b.frames = 64; b.left = z; b.right = z; b.values = knob; b.state = 0;
      gristle_process(&b); int any = 0; for (int i = 0; i < 64; ++i) any |= z[i]; CHECK(any == 0, "process: no working memory, the sound goes by untouched"); }
    for (int i = 0; i < 400; ++i) run_block(0, 0, 0.6);
    CHECK(lamp_peak[0] > 0, "process: the page's peak word is written (%d)", lamp_peak[0]);
    // more values reach the sound: VCF with drive 100 clips, VCA with drive 0 and a quiet input does not
    more_v[MORE_MODE] = 1; more_v[MORE_DRIVE] = 1000; lamp_clip[0] = 0;
    for (int i = 0; i < 50; ++i) run_block(0, 0, 0.9);
    int clip_vcf = lamp_clip[0];
    more_v[MORE_MODE] = 0; more_v[MORE_DRIVE] = 0; lamp_clip[0] = 0; knob[KNOB_BIAS] = 0;
    for (int i = 0; i < 50; ++i) run_block(0, 0, 0.05);
    CHECK(clip_vcf > 0 && lamp_clip[0] == 0, "process: mode and drive come from the more values (VCF hot clips %d, VCA quiet clips %d)", clip_vcf, lamp_clip[0]);
    run_block(0, 0, 0.5, 0);
    CHECK(1, "process: no more values handed: the starts are used (no crash)");
    knob[KNOB_BIAS] = 700; more_v[MORE_MODE] = 0; more_v[MORE_DRIVE] = 500;

    // ---- shift + a knob on the page
    frame(0, 0, OP1F_SHOWN_UP);
    int w0 = more_v[MORE_WAVE];
    turn(0, STEP, 1); frame(1, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_WAVE] == w0 + 1, "shift + blue: WAVE one step a detent (%d -> %d)", w0, more_v[MORE_WAVE]);
    turn(0, 10 * STEP, 1); frame(1, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_WAVE] == 3, "shift + blue: WAVE stops at the square (%d)", more_v[MORE_WAVE]);
    turn(1, STEP, 1); frame(1, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_MODE] == 1, "shift + ochre: MODE to VCF");
    turn(1, -STEP, 1); frame(1, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_MODE] == 0, "shift + ochre: MODE back to VCA");
    turn(2, 2 * STEP, 1); frame(1, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_PHASE] == 3 && knob[KNOB_BIAS] == 700 && more_v[MORE_SHAPE] == 53, "shift + grey (v0.1.7): FREE -> NOTES (3: %d); BIAS and SHAPE untouched", more_v[MORE_PHASE]);
    turn(2, 6 * STEP, 1); frame(1, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_PHASE] == 3, "shift + grey: stops at NOTES (%d)", more_v[MORE_PHASE]);
    turn(2, -9 * STEP, 1); frame(1, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_PHASE] == 0, "shift + grey: back to FREE (%d)", more_v[MORE_PHASE]);
    for (int i = 0; i < 30; ++i) { turn(3, STEP, 1); frame(1, 0, OP1F_SHOWN_UP, 500); }
    CHECK(more_v[MORE_DRIVE] == 650, "shift + red: DRIVE up (v0.1.6: clockwise more), 0.0 -> +3.6 dB (DRIVE 500 -> 650) in 30 slow detents (%d)", more_v[MORE_DRIVE]);
    turn(3, STEP / 2, 1); frame(1, 0, OP1F_SHOWN_UP, 500);
    CHECK(more_v[MORE_DRIVE] == 650, "half a detent does nothing yet");
    turn(3, STEP / 2, 1); frame(1, 0, OP1F_SHOWN_UP, 500);
    CHECK(more_v[MORE_DRIVE] == 655, "the other half makes the step (%d)", more_v[MORE_DRIVE]);
    for (int i = 0; i < 6; ++i) { turn(3, -2 * STEP, 1); frame(1, 0, OP1F_SHOWN_UP, 16); }
    CHECK(more_v[MORE_DRIVE] < 655 - 12 * 5 - 20, "shift + red: a fast turn down accelerates (DRIVE 655 -> %d in 12 detents)", more_v[MORE_DRIVE]);
    turn(3, 5 * STEP, 1); frame(0, 0, 0);                  // page not up: the turns are not ours
    more_v[MORE_DRIVE] = 655;
    frame(1, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_DRIVE] == 655, "turns made while the page is not up are dropped (%d)", more_v[MORE_DRIVE]);
    more_v[MORE_WAVE] = 2; more_v[MORE_SHAPE] = 53; more_v[MORE_DRIVE] = 500;

    // ---- the page
    { char t[12]; volts_text(t, GZ_BIAS_V[700]); printf("     BIAS 700: %s\n", t); }
    lamp_led[0] = 1; lamp_peak[0] = 12000; lamp_clip[0] = 0;
    frame(0, 0, OP1F_SHOWN_UP);
    printf("     page: %s\n", said.c_str());
    CHECK(said.find("<RATE>") != std::string::npos && said.find("3.53Hz") != std::string::npos, "page: SPEED in hertz, with Hz (3600 -> 3.53Hz)");
    { char t[12]; volts_text(t, GZ_BIAS_V[700]);
      CHECK(said.find("<BIAS>") != std::string::npos && said.find(t) != std::string::npos, "page: BIAS 700 shown in volts (%s)", t); }
    CHECK(said.find("<DEPTH>") != std::string::npos && said.find("60") != std::string::npos, "page: DEPTH 600 shown as 60");
    CHECK(said.find("<MIX>") != std::string::npos, "page: the MIX bar");
    CHECK(last_band == FLAG_RED, "page: the band's outline is lit while the rate LED is on");
    CHECK(band_fill == blend(BLACK, FLAG_RED, w256(600)), "page: the band filled by DEPTH (600: %04x)", band_fill);
    CHECK(last_edge == blend(blend(BOLT_WHITE, BLACK, w256(700)), FLAG_RED, 0), "page: the bolt's edge by BIAS without clipping (%04x)", last_edge);
    save("page_main.raw");
    lamp_led[0] = 0; frame(0, 0, OP1F_SHOWN_UP); frame(0, 0, OP1F_SHOWN_UP); frame(0, 0, OP1F_SHOWN_UP);
    CHECK(last_band != FLAG_RED && last_band != FLAG_DARK, "page: the band fades after the LED goes off (not at once)");
    for (int i = 0; i < 30; ++i) frame(0, 0, OP1F_SHOWN_UP);
    CHECK(last_band == FLAG_DARK, "page: and is dark a moment later");
    lamp_clip[0] = 7; lamp_peak[0] = 30000; frame(0, 0, OP1F_SHOWN_UP);
    CHECK(last_edge == FLAG_RED, "page: clipping turns the bolt's edge red");
    CHECK(last_bolt == blend(BLACK, BOLT_WHITE, w256(700)), "page: the bolt's fill is BIAS's (700), not the level's");
    save("page_clip.raw");
    frame(1, 0, OP1F_SHOWN_UP);
    printf("     shift page: %s\n", said.c_str());
    CHECK(said.find("[TRI]") != std::string::npos && said.find("<SHAPE>") == std::string::npos && said.find("<PHASE RST>") != std::string::npos
          && said.find("FREE") != std::string::npos, "shift page: the triangle's logo; PHASE RST FREE in SHAPE's place (no SHAPE)");
    CHECK(said.find("<RATE>") != std::string::npos && said.find("Hz") != std::string::npos, "shift page (v0.1.7): the rate shown, RATE and Hz, beside the wave's logo");
    CHECK(said.find("VCA") != std::string::npos && said.find("<DRIVE>") != std::string::npos && said.find("0.0dB") != std::string::npos,
          "shift page: MODE VCA and DRIVE in dB (DRIVE 500: 0.0dB)");
    save("page_shift.raw");
    more_v[MORE_MODE] = 1; more_v[MORE_WAVE] = 3; frame(1, 0, OP1F_SHOWN_UP);
    CHECK(said.find("VCF") != std::string::npos && said.find("[SQUARE]") != std::string::npos, "shift page: VCF and the square");
    save("page_shift_vcf.raw");
    more_v[MORE_MODE] = 0; more_v[MORE_WAVE] = 2;
    lamp_led[0] = 1; lamp_peak[0] = 20000; frame(0, 0, OP1F_SHOWN_UP | OP1F_SHOWN_OFF);
    CHECK(last_band == C(FLAG_DARK) || last_band < FLAG_RED, "page off: dimmed, the band unlit");
    int bright = 0; for (int y = 0; y < 224; ++y) for (int x = 0; x < 480; ++x) if ((fb[y][x] >> 11) > 24) bright = 1;
    CHECK(!bright, "page off: nothing at full brightness (dimmed to half)");
    save("page_off.raw");
    knob[KNOB_SPEED] = 8000; frame(0, 0, OP1F_SHOWN_UP);
    CHECK(said.find("39.") != std::string::npos && said.find("Hz") != std::string::npos, "page: SPEED 8000 shows 39.xHz");
    knob[KNOB_SPEED] = 0; frame(0, 0, OP1F_SHOWN_UP);
    CHECK(said.find("0.01") != std::string::npos, "page: SPEED 0 shows 0.01 Hz (the offset's creep)");
    knob[KNOB_SPEED] = 3600;

    // ---- the bolt as v0.1 drew it (one mask, never moved); v0.1.4: BIAS fills it from black, its edge white -> black
    lamp_peak[0] = 12000; lamp_clip[0] = 0;
    { int ok = 1, still = 1; unsigned prev = 0, eprev = 0xffff; int rising = 1;
      for (int b = 0; b <= 1000; b += 5) {
          knob[KNOB_BIAS] = b; frame(0, 0, OP1F_SHOWN_UP, 40);
          if (bolt_rows != 1 || edge_rows != 1) ok = 0;
          if (rows_moved != 0 || bolt_x_min < GPP_FLAG_X + GPP_BOLT_X || bolt_x_max >= GPP_FLAG_X + GPP_BOLT_X + GPP_BOLT_W) still = 0;
          if (b && (last_bolt >> 11) < (prev >> 11)) rising = 0;
          if (b && (last_edge >> 11) > (eprev >> 11)) rising = 0;
          eprev = last_edge;
          prev = last_bolt;
      }
      CHECK(ok, "bolt: painted whole, one mask for the bolt and one for its edge, at every BIAS");
      CHECK(still, "bolt: never moved or deformed (BIAS 0..1000)");
      CHECK(rising, "bolt: its fill brighter and its edge darker as BIAS rises");
      knob[KNOB_BIAS] = 0; knob[KNOB_DEPTH] = 0; frame(0, 0, OP1F_SHOWN_UP); unsigned at0 = last_bolt, e0 = last_edge, f0 = band_fill;
      save("page_low.raw");
      knob[KNOB_DEPTH] = 600; frame(0, 0, OP1F_SHOWN_UP); save("page_bias_0.raw");
      knob[KNOB_BIAS] = 1000; knob[KNOB_DEPTH] = 1000; frame(0, 0, OP1F_SHOWN_UP); unsigned at1000 = last_bolt, e1000 = last_edge, f1000 = band_fill;
      save("page_bias_100.raw");
      CHECK(at0 == BLACK && e0 == BOLT_WHITE, "bolt: at BIAS 0 a white outline, black inside (%04x, edge %04x)", at0, e0);
      CHECK(at1000 == blend(BLACK, BOLT_WHITE, 255) && e1000 == blend(BOLT_WHITE, BLACK, 255), "bolt: at 1000 white, its edge black (%04x, edge %04x)", at1000, e1000);
      CHECK(f0 == BLACK && f1000 == blend(BLACK, last_band, 255), "band: black inside at DEPTH 0 (%04x), filled with its red at 1000 (%04x)", f0, f1000);
      knob[KNOB_DEPTH] = 600;
      lamp_peak[0] = 32000; frame(0, 0, OP1F_SHOWN_UP); unsigned loud = last_bolt; lamp_peak[0] = 0; frame(0, 0, OP1F_SHOWN_UP);
      CHECK(loud == last_bolt, "bolt: the output level no longer changes it");
      knob[KNOB_BIAS] = 1000; frame(0, 0, OP1F_SHOWN_UP | OP1F_SHOWN_OFF);
      CHECK(last_bolt == C(at1000) || last_bolt < at1000, "bolt: switched off, dimmed with the page");
    }
    { int ok = 1; char t[12];
      static const struct { int v; const char* want; } V[] = { { 0, "2.94V" }, { 1000, "-8.30V" }, { 500, "-2.68V" } };
      for (unsigned i = 0; i < 3; ++i) { volts_text(t, GZ_BIAS_V[V[i].v]); if (strcmp(t, V[i].want)) ok = 0; printf("     BIAS %d: %s\n", V[i].v, t); }
      for (int b = 0; b <= 1000; ++b) { volts_text(t, GZ_BIAS_V[b]); double want = GZ_BIAS_V[b] / 16777216.0, got = atof(t);
          if (fabs(got - want) > 0.0051) ok = 0; }
      CHECK(ok, "page: BIAS in volts, its wiper's, to the hundredth at every value (+2.94 .. -8.30 V)"); }
    { int ok = 1; char t[12];
      for (int d = 0; d <= 1000; ++d) { db_text(t, drive_tenths_db(d)); double want = (d - 500) * 0.024, got = atof(t);
          if (fabs(got - want) > 0.051) ok = 0; }
      db_text(t, drive_tenths_db(0)); if (strcmp(t, "-12.0dB")) ok = 0;
      db_text(t, drive_tenths_db(1000)); if (strcmp(t, "12.0dB")) ok = 0;
      db_text(t, drive_tenths_db(500)); if (strcmp(t, "0.0dB")) ok = 0;
      CHECK(ok, "page: DRIVE in dB (v0.1.6: -12.0 at 0 .. 12.0 at 1000, 0.0 at 500, to the tenth at every value)"); }
    more_v[MORE_DRIVE] = 1000; frame(1, 0, OP1F_SHOWN_UP);
    CHECK(said.find("<DRIVE>") != std::string::npos && said.find("12.0dB") != std::string::npos && said.find("-12.0dB") == std::string::npos, "shift page: DRIVE 1000 shown as DRIVE 12.0dB");
    CHECK(bar_boxes == 0, "shift page: DRIVE has no bar, the value only (%d bar lines)", bar_boxes);
    frame(0, 0, OP1F_SHOWN_UP);
    CHECK(bar_boxes == GPP_BAR_LINES, "main page: MIX keeps its bar (%d lines)", bar_boxes);
    frame(1, 0, OP1F_SHOWN_UP);
    { int stray = 0; for (int y = 0; y < 224; ++y) for (int x = GPP_FLAG_X + GPP_FLAG_S; x < GPP_RIGHT_X - 124; ++x) if (fb[y][x]) ++stray;
      CHECK(stray == 0, "shift page: nothing between the flag and the right slot (%d pixels)", stray); }
    more_v[MORE_DRIVE] = 0; frame(1, 0, OP1F_SHOWN_UP);
    { int stray = 0; for (int y = 0; y < 224; ++y) for (int x = GPP_FLAG_X + GPP_FLAG_S; x < GPP_RIGHT_X - 124; ++x) if (fb[y][x]) ++stray;
      CHECK(said.find("-12.0dB") != std::string::npos && stray == 0, "shift page: -12.0dB, the widest, clear of the flag (%d pixels)", stray); }
    more_v[MORE_DRIVE] = 500;
    CHECK(lines_ever == 0, "the page paints no lines at all (%d)", lines_ever);

    // ---- v0.1.1 (from v0.2): SPEED's steps by the turn's speed (as the MF-102's FREQ)
    knob[KNOB_SPEED] = 4000; frame(0, 0, OP1F_SHOWN_UP, 500);
    { Op1fInput e; memset(&e, 0, sizeof e); e.bytes = sizeof e; e.what = OP1F_TURN; e.key = KNOB_SPEED; e.turn = STEP; e.shift = 0; e.mine = 1;
      CHECK(gristle_input(&e) == 1, "SPEED: blue without shift is the pack's on its page"); }
    frame(0, 0, OP1F_SHOWN_UP, 500);
    CHECK(knob[KNOB_SPEED] == 4005, "SPEED: a slow detent moves 5 steps (%d)", knob[KNOB_SPEED]);
    turn(0, -STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 500);
    CHECK(knob[KNOB_SPEED] == 4000, "SPEED: and back (%d)", knob[KNOB_SPEED]);
    turn(0, 6 * STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 500);
    CHECK(knob[KNOB_SPEED] == 4000 + 6 * 40, "SPEED: 6 detents at once, 40 each (%d)", knob[KNOB_SPEED]);
    for (int i = 0; i < 20; ++i) { turn(0, 4 * STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 16); }
    CHECK(knob[KNOB_SPEED] == 8000, "SPEED: a fast spin reaches the top and stops there (%d)", knob[KNOB_SPEED]);
    knob[KNOB_SPEED] = 2302; frame(0, 0, OP1F_SHOWN_UP, 500); turn(0, STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 500);
    knob[KNOB_SPEED] -= 1; turn(0, STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 500);   // read back a step low, as the stock knob word does
    CHECK(knob[KNOB_SPEED] == 2312, "SPEED: a read-back a step low still gives even 5-step detents (%d)", knob[KNOB_SPEED]);
    turn(0, 3 * STEP, 0); frame(0, 0, 0); frame(0, 0, OP1F_SHOWN_UP, 500);
    CHECK(knob[KNOB_SPEED] == 2312, "SPEED: turns while the page is down are dropped (%d)", knob[KNOB_SPEED]);
    knob[KNOB_SPEED] = 3600;

    // ---- v0.1.3 (Krikor): DEPTH, BIAS and MIX (0..1000, shown 0..100) turned by the pack in fine steps, faster with speed
    { Op1fInput e; memset(&e, 0, sizeof e); e.bytes = sizeof e; e.what = OP1F_TURN; e.turn = STEP; e.mine = 1;
      int all = 1; for (int k = 1; k < 4; ++k) { e.key = k; if (gristle_input(&e) != 1) all = 0; }
      CHECK(all, "DEPTH, BIAS, MIX: turns without shift are the pack's on its page"); }
    frame(0, 0, OP1F_SHOWN_UP, 500);                       // (the three detents above, applied)
    knob[KNOB_DEPTH] = 500; knob[KNOB_BIAS] = 500; knob[KNOB_MIX] = 500; frame(0, 0, OP1F_SHOWN_UP, 500);
    turn(1, STEP, 0); turn(2, STEP, 0); turn(3, STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 500);
    CHECK(knob[KNOB_DEPTH] == 505 && knob[KNOB_BIAS] == 505 && knob[KNOB_MIX] == 505,
          "a slow detent: DEPTH, BIAS, MIX +5 of 1000 (%d, %d, %d)", knob[KNOB_DEPTH], knob[KNOB_BIAS], knob[KNOB_MIX]);
    { int n = 0; knob[KNOB_BIAS] = 0; frame(0, 0, OP1F_SHOWN_UP, 500);
      while (knob[KNOB_BIAS] < 1000 && n < 1000) { turn(2, STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 500); ++n; }
      CHECK(n == 200, "BIAS: 200 slow detents from 0 to 1000 (%d)", n);
      n = 0; knob[KNOB_DEPTH] = 0; frame(0, 0, OP1F_SHOWN_UP, 500);
      while (knob[KNOB_DEPTH] < 1000 && n < 1000) { turn(1, STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 500); ++n; }
      CHECK(n == 200, "DEPTH: 200 slow detents from 0 to 1000 (%d)", n);
      n = 0; knob[KNOB_MIX] = 1000; frame(0, 0, OP1F_SHOWN_UP, 500);
      while (knob[KNOB_MIX] > 0 && n < 1000) { turn(3, -STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 500); ++n; }
      CHECK(n == 200, "MIX: 200 slow detents from 1000 to 0 (%d)", n);
      n = 0; more_v[MORE_DRIVE] = 0; frame(1, 0, OP1F_SHOWN_UP, 500);
      while (more_v[MORE_DRIVE] < 1000 && n < 1000) { turn(3, STEP, 1); frame(1, 0, OP1F_SHOWN_UP, 500); ++n; }
      CHECK(n == 200, "DRIVE: 200 slow detents clockwise from -12 to +12 dB (%d)", n); more_v[MORE_DRIVE] = 500; }
    knob[KNOB_BIAS] = 0; frame(0, 0, OP1F_SHOWN_UP, 500);
    for (int i = 0; i < 10; ++i) { turn(2, 3 * STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 16); }
    CHECK(knob[KNOB_BIAS] > 30 * 5 * 3, "BIAS: a fast spin accelerates (30 detents: %d, slow would be 150)", knob[KNOB_BIAS]);
    for (int i = 0; i < 60; ++i) { turn(2, 4 * STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 16); }
    CHECK(knob[KNOB_BIAS] == 1000, "BIAS: stops at 1000 (%d)", knob[KNOB_BIAS]);
    knob[KNOB_DEPTH] = 400; frame(0, 0, OP1F_SHOWN_UP, 500); turn(1, STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 500);
    knob[KNOB_DEPTH] -= 1; turn(1, STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 500);
    CHECK(knob[KNOB_DEPTH] == 410, "DEPTH: a read-back a step low still gives even 5-step detents (%d)", knob[KNOB_DEPTH]);
    turn(2, 3 * STEP, 0); frame(0, 0, 0); knob[KNOB_BIAS] = 600; frame(0, 0, OP1F_SHOWN_UP, 500);
    CHECK(knob[KNOB_BIAS] == 600, "BIAS: turns while the page is down are dropped (%d)", knob[KNOB_BIAS]);
    knob[KNOB_DEPTH] = 600; knob[KNOB_BIAS] = 700; knob[KNOB_MIX] = 1000;

    // ---- v0.1.4 (Krikor 2026-12-15): the clicks, the clock lock, PHASE RST, BIAS clean
    frame(0, 0, OP1F_SHOWN_UP);
    CHECK(click(KEY_BLUE_CLICK, 0) == 1, "blue click: taken");
    frame(0, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_LOCK] == 1, "blue click: the LFO locked");
    printf("     page: %s\n", said.c_str());
    CHECK(said.find("<SYNC>") != std::string::npos && said.find("1/4") != std::string::npos && said.find("<RATE>") == std::string::npos,
          "page locked: SYNC and the division (1/4) in SPEED's place");
    CHECK(click(KEY_BLUE_CLICK, 1) == 1, "shift + blue click: the pack's (v0.1.6: WIDE; tested below)");
    frame(0, 0, OP1F_SHOWN_UP); more_v[MORE_WIDE] = 0;
    knob[KNOB_SPEED] = 3600; turn(0, 2 * STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 500);
    CHECK(more_v[MORE_DIV] == 4 && knob[KNOB_SPEED] == 3600, "locked: blue turns step the division, one a detent (1/4 -> %s), SPEED kept", more_v[MORE_DIV] == 4 ? "1/16" : "?");
    for (int i = 0; i < 6; ++i) { turn(0, 3 * STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 16); }
    CHECK(more_v[MORE_DIV] == 6, "locked: a fast turn stops at 1/64 (no acceleration past it: %d)", more_v[MORE_DIV]);
    turn(0, -20 * STEP, 0); frame(0, 0, OP1F_SHOWN_UP, 500);
    CHECK(more_v[MORE_DIV] == 0, "locked: and down to a bar (%d)", more_v[MORE_DIV]);
    more_v[MORE_DIV] = 4;
    CHECK(click(KEY_RED_CLICK, 1) == 1, "shift + red click: the pack's (v0.1.6: INPUT; tested below)");
    frame(0, 0, OP1F_SHOWN_UP); more_v[MORE_INPUT] = 0;
    CHECK(click(KEY_RED_CLICK, 0) == 1, "red click while locked: taken");
    frame(0, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_GROUP] == 1 && said.find("1/16.") != std::string::npos, "red click: dotted, shown 1/16. (%s)", said.c_str());
    click(KEY_RED_CLICK, 0); frame(0, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_GROUP] == 2 && said.find("1/16T") != std::string::npos, "red click: triplet, shown 1/16T");
    save("page_sync.raw");
    click(KEY_RED_CLICK, 0); frame(0, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_GROUP] == 0, "red click: back to normal");
    // the sound locked: the division that plays, and the fall-back past 39 Hz
    more_v[MORE_DIV] = 6; block_period = 60211200u;                       // 1/64 at 120 BPM: 32 Hz
    for (int i = 0; i < 4; ++i) run_block(0, 0, 0.3);
    frame(0, 0, OP1F_SHOWN_UP);
    CHECK(lamp_div[0] == 6 && said.find("1/64") != std::string::npos, "locked at 120 BPM: 1/64 plays and is shown");
    block_period = 36126720u;                                             // 200 BPM: 1/64 would be 53 Hz
    for (int i = 0; i < 4; ++i) run_block(0, 0, 0.3);
    frame(0, 0, OP1F_SHOWN_UP);
    CHECK(lamp_div[0] == 5 && said.find("1/32") != std::string::npos, "locked at 200 BPM: 1/64 asked, 1/32 plays and is shown (past 39 Hz)");
    block_period = 60211200u; more_v[MORE_DIV] = 2;
    { GzState* st = (GzState*)state_mem; run_block(0, 0, 0.3);
      CHECK(st->lk_on && st->lk_n == (gz_u32)22050 * 256, "locked: a quarter at 120 BPM is a cycle of 22,050 samples (%u / 256)", st->lk_n); }
    // PHASE RST
    CHECK(click(KEY_OCHRE_CLICK, 1) == 0, "shift + ochre click: left to the unit (v0.1.4 beta)");
    // v0.1.7: START and BARS gone; an older sound's 1 / 2 shows and plays FREE, and the tape is never asked
    { GzState* st = (GzState*)state_mem; int asked = tape_asked;
      for (int old = 1; old <= 2; ++old) {
        more_v[MORE_PHASE] = old; frame(1, 0, OP1F_SHOWN_UP);
        int shown = said.find("FREE") != std::string::npos && said.find("NOTES") == std::string::npos;
        block_playing = 0; run_block(0, 0, 0.3); gz_u32 was = st->lk_ph; block_playing = 1;
        tape.flags = OP1F_TAPE_PLAYS | OP1F_TAPE_NORMAL | OP1F_TAPE_MOVES; tape.place = 22050 * 5 + 1000; run_block(0, 0, 0.3);
        CHECK(shown && (st->lk_ph == was + 16u * 1024u || st->lk_ph + st->lk_n == was + 16u * 1024u) && tape_asked == asked,
              "phase %d (v0.1.6's %s): shown FREE, plays FREE (the tape's start does not set it back), the tape not asked", old, old == 1 ? "START" : "BARS");
        tape.flags = 0; }
      turn(2, -STEP, 1); frame(1, 0, OP1F_SHOWN_UP);
      CHECK(more_v[MORE_PHASE] == 0, "shift + grey back from an old START / BARS: FREE (%d)", more_v[MORE_PHASE]);
      save("page_shift_sync.raw"); }
    turn(2, STEP, 1); frame(1, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_PHASE] == 3 && said.find("NOTES") != std::string::npos, "shift + grey: NOTES");
    { GzState* st = (GzState*)state_mem; run_block(0, 0, 0.3);
      Op1fNote n; memset(&n, 0, sizeof n); n.bytes = sizeof n; n.what = OP1F_NOTE_BEGINS; n.host = 1; n.note = 60; n.velocity = 100;
      gristle_note(&n); gz_u32 was = st->lk_ph; run_block(0, 0, 0.3);
      CHECK(st->lk_ph == was + 16u * 1024u, "NOTE: a drum note does not move a synth place's phase");
      n.host = 0; gristle_note(&n); run_block(0, 0, 0.3);
      CHECK(st->lk_ph == 16u * 1024u, "NOTE: a synth note sets it back (%u)", st->lk_ph);
      n.what = OP1F_NOTE_ENDS; gristle_note(&n); was = st->lk_ph; run_block(0, 0, 0.3);
      CHECK(st->lk_ph == was + 16u * 1024u, "NOTE: a note's end does not"); }
    save("page_shift_notes.raw");
    turn(2, -3 * STEP, 1); frame(1, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_PHASE] == 0, "shift + grey: back to FREE");
    // unlock
    click(KEY_BLUE_CLICK, 0); frame(0, 0, OP1F_SHOWN_UP);
    CHECK(more_v[MORE_LOCK] == 0 && said.find("<RATE>") != std::string::npos, "blue click again: free, SPEED in Hz again");
    run_block(0, 0, 0.3);
    CHECK(lamp_div[0] == -1, "free: no division plays");
    frame(1, 0, OP1F_SHOWN_UP);
    CHECK(click(KEY_RED_CLICK, 0) == 0, "red click while free: left to the unit");
    // BIAS clean
    knob[KNOB_DEPTH] = 600; knob[KNOB_BIAS] = 100; more_v[MORE_WAVE] = 2; run_block(0, 0, 0.3);
    CHECK(click(KEY_GREY_CLICK, 1) == 1, "shift + grey click: taken");
    frame(1, 0, OP1F_SHOWN_UP);
    { GzValues v = { knob[KNOB_SPEED], 600, 0, 1000, 2, 0, GZ_SHAPE_FIXED, 500 };
      int want = gz_bias_clean(&v, knob[KNOB_SPEED]);
      CHECK(knob[KNOB_BIAS] == want && abs(gz_gate_mid(&v, knob[KNOB_SPEED], want) - (int)GZ_GATE_CLEAN) < (1 << 24) / 50,
            "shift + grey click: BIAS clean, %d (the gate's swing centred on -1.5 V)", knob[KNOB_BIAS]); }
    CHECK(click(KEY_GREY_CLICK, 0) == 0 && click(KEY_OCHRE_CLICK, 0) == 0 && click(KEY_OCHRE_CLICK, 1) == 0,
          "grey and ochre clicks, shift + ochre click: left to the unit");
    { int was = knob[KNOB_BIAS]; click(KEY_GREY_CLICK, 1); frame(0, 0, 0); knob[KNOB_BIAS] = 0; frame(1, 0, OP1F_SHOWN_UP);
      CHECK(knob[KNOB_BIAS] == 0, "a click made while the page is down is dropped (%d)", knob[KNOB_BIAS]); knob[KNOB_BIAS] = was; }
    // an old sound: four more values only
    more_v[MORE_LOCK] = 1; run_block(0, 0, 0.3, 1, 4);
    CHECK(lamp_div[0] == -1, "a sound saved by v0.1.3 (four more values): the LFO free");
    more_v[MORE_LOCK] = 0;
    // SHAPE: the sound no longer reads it
    { GzState* st = (GzState*)state_mem; more_v[MORE_SHAPE] = 0; run_block(0, 1, 0.3); for (int i = 0; i < 300; ++i) run_block(0, 0, 0.3); int a = st->tri;
      more_v[MORE_SHAPE] = 100; run_block(0, 1, 0.3); for (int i = 0; i < 300; ++i) run_block(0, 0, 0.3);
      CHECK(st->tri == a, "SHAPE fixed: the old more value changes nothing"); more_v[MORE_SHAPE] = 53; }
    // ---- v0.1.6: SPEED's WIDE range on shift + blue click
    { knob[KNOB_SPEED] = 8000; more_v[MORE_WIDE] = 0;
      CHECK(click(54, 1) == 1, "WIDE: shift + blue click is the pack's"); frame(1, 0, OP1F_SHOWN_UP);
      CHECK(more_v[MORE_WIDE] == 1 && said.find("{WIDE}") != std::string::npos && said.find("logo-over-flag") == std::string::npos, "WIDE: shift + blue click switches it on, WIDE beside RATE and the logo clear of the flag on the shift page (%d)", more_v[MORE_WIDE]);
      save("page_shift_wide.raw");
      frame(0, 0, OP1F_SHOWN_UP);
      CHECK(said.find("<RATE>") != std::string::npos && said.find("{WIDE}") != std::string::npos && said.find("99.0Hz") != std::string::npos, "WIDE: SPEED 8000 shows 99.0Hz, WIDE beside RATE");
      save("page_wide.raw");
      run_block(0, 1, 0.3); GzState* st = (GzState*)state_mem; int up_w = 0; for (int i = 0; i < 4; ++i) run_block(0, 0, 0.3);
      up_w = gz_speed_tab(gz_up_tab(1), 8000);
      CHECK(up_w == GZ_SPEED_UP_W[1000] && st->magic == (gz_u32)GZ_MAGIC, "WIDE: the sound takes WIDE's table");
      more_v[MORE_LOCK] = 1; frame(0, 0, OP1F_SHOWN_UP);
      CHECK(said.find("<SYNC>") != std::string::npos && said.find("{WIDE}") != std::string::npos, "WIDE: the tag beside SYNC while locked");
      more_v[MORE_WAVE] = 3; frame(1, 0, OP1F_SHOWN_UP);
      CHECK(said.find("<SYNC>") != std::string::npos && said.find("{WIDE}") != std::string::npos && said.find("[SQUARE]") != std::string::npos && said.find("logo-over-flag") == std::string::npos,
            "shift page (v0.1.7): SYNC, WIDE and the logo, the widest label row, clear of the flag");
      save("page_shift_sync_wide.raw"); more_v[MORE_WAVE] = 2; more_v[MORE_LOCK] = 0;
      click(54, 1); frame(1, 0, OP1F_SHOWN_UP);
      CHECK(more_v[MORE_WIDE] == 0 && said.find("{WIDE}") == std::string::npos, "WIDE: and off again, no tag");
      click(54, 0); frame(0, 0, OP1F_SHOWN_UP);
      CHECK(more_v[MORE_WIDE] == 0 && more_v[MORE_LOCK] == 1, "WIDE: a blue click without shift is still the lock"); click(54, 0); frame(0, 0, OP1F_SHOWN_UP);
      knob[KNOB_SPEED] = 3600; }
    // ---- v0.1.6: the INPUT modes on shift + red click (the live input as The Ring's EXT)
    { more_v[MORE_INPUT] = 0; test_kind = 0; test_headset = 0;
      for (int i = 0; i < 128; ++i) test_input[i] = (i & 1) ? -0x20000000 : 0x30000000;      // L +0.375, R -0.25
      CHECK(click(57, 1) == 1, "INPUT: shift + red click is the pack's"); frame(1, 0, OP1F_SHOWN_UP);
      CHECK(more_v[MORE_INPUT] == 1, "INPUT: NORMAL -> INPUT (%d)", more_v[MORE_INPUT]);
      int mix = knob[KNOB_MIX]; knob[KNOB_MIX] = 0;                 // MIX 0: the dry comes out, which is now the input
      run_block(0, 1, 0.5); run_block(0, 0, 0.5);
      int okl = 1; for (int i = 0; i < 64; ++i) if (abs(left[i] - 0x30000000) > 128 || abs(right_[i] + 0x20000000) > 128) okl = 0;
      CHECK(okl && lamp_heard[0] == HEARD_INPUT, "INPUT: the block is the live input (the place's own sound not heard; MIX 0 shows the dry)");
      frame(0, 0, OP1F_SHOWN_UP);
      CHECK(said.find("(mic)") != std::string::npos && said.find("{INPUT}") != std::string::npos, "INPUT: the mic's icon and the tag beside MIX"); save("page_input_mic.raw");
      click(57, 1); frame(1, 0, OP1F_SHOWN_UP);
      CHECK(more_v[MORE_INPUT] == 2, "INPUT: -> INPUT + SIGNAL (%d)", more_v[MORE_INPUT]);
      test_kind = 1; run_block(0, 0, 0.5);
      frame(1, 0, OP1F_SHOWN_UP);
      CHECK(said.find("(line)") != std::string::npos && said.find("{IN+SIG}") != std::string::npos && said.find("<DRIVE>") != std::string::npos, "INPUT + SIGNAL: line in's icon and the tag beside DRIVE on the shift page");
      save("page_shift_input.raw");
      for (int i = 0; i < 128; ++i) test_input[i] = 0x7fffffff;
      int sum_ok = 1;
      { int l0[64], r0[64]; for (int i = 0; i < 64; ++i) { l0[i] = 0x60000000; r0[i] = -5; }
        gz_take_input_c(l0, r0, test_input, 64, 1); for (int i = 0; i < 64; ++i) if (l0[i] != 0x7fffffff || r0[i] != 0x7ffffffa) sum_ok = 0; }
      CHECK(sum_ok, "INPUT + SIGNAL: the sum saturates at full scale");
      test_kind = 2; run_block(0, 0, 0.5); frame(0, 0, OP1F_SHOWN_UP);
      CHECK(lamp_heard[0] == HEARD_NO_INPUT && said.find("(closed red)") != std::string::npos && said.find("{IN+SIG}") != std::string::npos, "INPUT: no mic or line input open (radio): the signal plays, a red crossed socket");
      save("page_no_input.raw");
      click(57, 1); frame(1, 0, OP1F_SHOWN_UP);
      CHECK(more_v[MORE_INPUT] == 0 && said.find("{IN") == std::string::npos, "INPUT: -> NORMAL, no tag (%d)", more_v[MORE_INPUT]);
      run_block(0, 0, 0.5);
      CHECK(lamp_heard[0] == HEARD_SIGNAL, "NORMAL: the place's sound");
      more_v[MORE_INPUT] = 1; test_kind = 0; run_block(0, 0, 0.5, 1, 8);
      CHECK(lamp_heard[0] == HEARD_SIGNAL, "a sound saved by v0.1.5 (eight more values): NORMAL, the input not read");
      more_v[MORE_INPUT] = 0; knob[KNOB_MIX] = mix; test_kind = 0; }
    // ---- v0.1.6: the level cap reaches the card's blocks (VCF hot, a quiet input)
    { more_v[MORE_MODE] = 1; more_v[MORE_DRIVE] = 1000; knob[KNOB_BIAS] = 1000; knob[KNOB_DEPTH] = 1000; more_v[MORE_WAVE] = 0;
      run_block(0, 1, 0.03); for (int i = 0; i < 400; ++i) run_block(0, 0, 0.03);
      GzState* st = (GzState*)state_mem;
      CHECK(st->cap_lg < 0, "level cap: acts at VCF, BIAS and DEPTH full, DRIVE +12 dB, a -30 dBFS sine (%.1f dB)", st->cap_lg / 65536.0 * 6.0206);
      more_v[MORE_MODE] = 0; more_v[MORE_DRIVE] = 500; knob[KNOB_BIAS] = 700; knob[KNOB_DEPTH] = 600; more_v[MORE_WAVE] = 2; }
    held_test();
    printf("%d passed, %d failed\n", passes, fails);
    return fails != 0;
}
