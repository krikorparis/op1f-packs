// glue_test.cpp: runs ringmod.cpp's card functions on a computer with stand-ins for the base's helpers.
// Not a proof that the pack works on the unit (only the unit's log can say that); it checks the pack's own logic:
// stereo blocks with and without more values, the carrier's source and its fallback, the lamps, shift + knob turns and
// the red click becoming more values, FREQ's own steps by the turn's speed (v0.8), the keys the page does not know, and the page. The stand-ins paint into a
// 480 x 224 picture, written as page_*.ppm, so that the page can be looked at.
//   g++ -std=gnu++11 -DOP1F_HOST -I../../module -include glue_prelude.h glue_test.cpp -o glue_test && ./glue_test
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <string>

// The live input's two places are the unit's: here they are two words of the test's own.
static volatile unsigned fake_route = 0;
static int fake_block[128];
#define RM_INPUT_ROUTE fake_route
#define RM_INPUT_BLOCK ((const int*)fake_block)
static volatile unsigned fake_kind = 0;                   // the input's kind word and the headset byte
static volatile unsigned char fake_headset = 0;
#define RM_INPUT_KIND fake_kind
#define RM_HEADSET fake_headset
#include "ringmod.cpp"
#define E565(r, g, b) ((unsigned)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

// ---- stand-ins for the base
static int knob[4] = { 500, 0, 4000, 100 };                // v0.10: lfo rate (blue), amount (ochre), frequency (grey), mix (red)
static const int knob_hi[4] = { 1000, 100, 8000, 100 };
static int more_v[9] = { 0, 0, 1, 30, 0, 0, 2, 0, 0 };     // wave, offset, range, drive, source; v0.11 lock, division, group, phase
static int param_sets, round_down;   // round_down: FREQ comes back a step low, as through the unit's knob word
static unsigned short fb[224][480];
static std::string said;                                   // what the page painted, as text: glyphs, words, icons
static unsigned glyph_colour[256];                         // the colour of each glyph in `said`, by its place there

static void put(int x, int y, unsigned c) { if (x >= 0 && x < 480 && y >= 0 && y < 224) fb[y][x] = (unsigned short)c; }
static unsigned mixpx(unsigned p, unsigned c, int wgt) {
    int pr = p >> 11, pg = (p >> 5) & 63, pb = p & 31, cr = c >> 11, cg = (c >> 5) & 63, cb = c & 31;
    pr += ((cr - pr) * wgt) >> 8; pg += ((cg - pg) * wgt) >> 8; pb += ((cb - pb) * wgt) >> 8;
    return (unsigned)((pr << 11) | (pg << 5) | pb);
}

extern "C" void op1f_log(int, const char*, int, const char* format, ...) {
    va_list a; va_start(a, format); printf("     log: "); vprintf(format, a); printf("\n"); va_end(a);
}
extern "C" int op1f_paint_text(void*, int, int, const char*, unsigned, int) { return 0; }
extern "C" void op1f_paint_box(void*, int x, int y, int w, int h, unsigned colour) {
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) put(x + i, y + j, colour);
}
extern "C" void op1f_paint_line(void*, int x0, int y0, int x1, int y1, int, unsigned colour) {
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) { put(x0, y0, colour); if (x0 == x1 && y0 == y1) break; int e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; } }
}
extern "C" void op1f_paint_block(void*, int x, int y, int w, int h, const unsigned short* px, int stride, int) {
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) put(x + i, y + j, px[j * stride + i]);
}
static int shape_of(const unsigned char* p) {              // which of the eye's shapes a cover lies in, -1 none
    if (p < RME_RUNS || p >= RME_RUNS + sizeof RME_RUNS) return -1;
    unsigned at = (unsigned)(p - RME_RUNS);
    for (int i = RMS_COUNT - 1; i >= 0; --i) if (RME_SHAPE[i].at <= at && RME_SHAPE[i].h) return i;
    return -1;
}
static int last_slit = -1, last_disc = -1;
static int mask_calls, mask_pixels, bolt_calls, bolt_on_icon, bolt_at_edge, bolt_dimmed;                         // op1f_paint_mask calls and pixels in a frame
extern "C" void op1f_paint_mask(void*, int x, int y, int w, int h, const unsigned char* cover, int stride, unsigned colour) {
    ++mask_calls; mask_pixels += w * h;
    { int sh = shape_of(cover); if (sh >= RMS_SLIT && sh < RMS_RIM) last_slit = sh - RMS_SLIT; else if (sh >= RMS_DISC && sh < RMS_SLIT) last_disc = sh - RMS_DISC; }
    if (cover >= RMB_MASK && cover < RMB_MASK + sizeof RMB_MASK) {             // a chunk of lightning
        ++bolt_calls;
        if (said.find('~') == std::string::npos) said += "~";
        for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i)
            if (cover[j * stride + i] && x + i >= 240 - 16 - 4 && x + i < 240 + 16 + 4 && y + j >= RMP_ICON_Y - 4 && y + j < RMP_ICON_Y + RMP_ICON_SIZE + 4) ++bolt_on_icon;
        if (x <= 0 || x + w >= 480 || y <= 0 || y + h >= 224) ++bolt_at_edge;
        if (colour != RME_PAL[RME_WHITE] && colour != RME_PAL[RME_DISC]) bolt_dimmed = 1;
    }
    for (int i = 0; i < (int)sizeof(RMP_GLYPH) / (int)sizeof(RMP_GLYPH[0]); ++i)
        if (RMP_GLYPH[i].cover == cover) { if (said.size() < 256) glyph_colour[said.size()] = colour; said += RMP_GLYPH_CHARS[i]; }
    static const char* const W[] = { "FREQ", "MIX", "LFO RATE", "AMOUNT", "RANGE", "DRIVE", "WAVE", "OFFSET", "LO", "HI", "SINE", "SQR",
                                     "OFF", "HZ", "KHZ", "SHIFT", "PHASE", "FREE", "NOTES" };
    static_assert(sizeof(W) / sizeof(W[0]) == RMW_COUNT, "the test's words are the page's");
    for (int i = 0; i < RMW_COUNT; ++i) if (RMP_WORD[i].cover == cover) { said += " <"; said += W[i]; said += "> "; }
    static const char* const I[] = { "MIC", "HEADSET", "LINE", "RADIO", "USB", "RESAMPLE", "INPUT", "CLOSED" };
    static_assert(sizeof(I) / sizeof(I[0]) == RMI_COUNT, "the test's icons are the page's");
    if (cover == RMP_WAVE_SINE) said += " [SINE] ";
    if (cover == RMP_WAVE_SQR) said += " [SQR] ";
    for (int i = 0; i < RMI_COUNT; ++i) if (RMP_ICON[i] == cover) { said += " {"; said += I[i]; said += (colour == RED ? ":red" : ""); said += "} "; }
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) {
        int cv = cover[j * stride + i]; if (!cv) continue;
        int xx = x + i, yy = y + j; if (xx < 0 || xx >= 480 || yy < 0 || yy >= 224) continue;
        fb[yy][xx] = (unsigned short)mixpx(fb[yy][xx], colour, cv + (cv >> 7));
    }
}
extern "C" int op1f_param_heard(const Op1fCard*, unsigned, unsigned, unsigned index, int* out) { *out = knob[index]; return 0; }
extern "C" int op1f_param_get(const Op1fCard*, unsigned, unsigned, unsigned index, int* out) { *out = knob[index]; return 0; }
extern "C" int op1f_param_set(const Op1fCard*, unsigned, unsigned, unsigned index, int value) {
    ++param_sets; knob[index] = value < 0 ? 0 : value > knob_hi[index] ? knob_hi[index] : value;
    if (round_down && index == 2 && knob[index] > 0) --knob[index];
    return 0;
}
extern "C" int op1f_more_get(const Op1fCard*, unsigned, unsigned, unsigned index, int* out) { *out = more_v[index]; return 0; }
extern "C" int op1f_more_heard(const Op1fCard*, unsigned, unsigned, unsigned index, int* out) { *out = more_v[index]; return 0; }
extern "C" int op1f_more_set(const Op1fCard*, unsigned, unsigned, unsigned index, int value) {
    static const int hi[9] = { 1, 100, 1, 100, 1, 1, 6, 2, 1 };
    more_v[index] = value < 0 ? 0 : value > hi[index] ? hi[index] : value; return 0;
}

static Op1fEffect table;
static Op1fAsk asks[1];
extern "C" const Op1fCard op1f_card_ringmod = { 0x44524143, 64, 10, 1, "ringmod", ringmod_frame, 0, 0, ringmod_input, 0, 0, asks, 1 };

static int fails = 0;
#define CHECK(c, ...) do { int ok_ = (c); printf("  [%s] ", ok_ ? "PASS" : "FAIL"); printf(__VA_ARGS__); printf("\n"); fails += !ok_; } while (0)

static void save(const char* name) {
    FILE* f = fopen(name, "wb"); fprintf(f, "P6\n480 224\n255\n");
    for (int y = 0; y < 224; ++y) for (int x = 0; x < 480; ++x) {
        unsigned p = fb[y][x]; unsigned char rgb[3] = { (unsigned char)((p >> 11) << 3), (unsigned char)(((p >> 5) & 63) << 2), (unsigned char)((p & 31) << 3) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void frame(Op1fFrame* f) {
    memset(fb, 0, sizeof fb); said.clear(); mask_calls = mask_pixels = bolt_calls = bolt_at_edge = 0; last_slit = last_disc = -1;
    for (int y = 12; y < 33; ++y) for (int x = 180; x < 300; ++x) fb[y][x] = 0xffff;   // the base's name on its blank page
    f->ms += 16;                                                                         // about 60 frames a second
    ringmod_frame(f);
}
static int name_shows() { for (int y = 12; y < 33; ++y) for (int x = 180; x < 300; ++x) if (fb[y][x] == 0xffff) return 1; return 0; }
static int has(const char* t) { return said.find(t) != std::string::npos; }
static int icons() { int n = 0; for (size_t p = said.find('{'); p != std::string::npos; p = said.find('{', p + 1)) ++n; return n; }
// The colour of the first glyph painted after a word, e.g. the value under <FREQ>; 0x10000 if none.
static unsigned value_colour(const char* word) {
    size_t p = said.find(word); if (p == std::string::npos) return 0x10000u;
    for (p += strlen(word); p < said.size() && p < 256; ++p) {
        char c = said[p];
        if (c == '<' || c == '{') break;
        if (c != ' ' && c != '>') return glyph_colour[p];
    }
    return 0x10000u;
}

static RmValues lo_v;
static int bloody(unsigned p) { return (int)(p >> 11) >= (int)(RME_PAL[RME_BLOOD] >> 11) - 2 && ((p >> 5) & 63) <= 4 && p != RME_PAL[RME_INSIDE]; }
int main() {
    const char* names[4] = { "lfo rate", "amount", "frequency", "mix" };
    for (int i = 0; i < 4; ++i) strcpy(table.params[i].name, names[i]);
    asks[0].kind = 7; asks[0].bytes = 196; asks[0].what = &table;

    printf("1. process: stereo blocks with more values, and one without (an older base)\n");
    static unsigned char state[1024];
    memset(state, 0, sizeof state);
    int left[64], right[64];
    int values[4] = { 500, 0, 4800, 100 };                 // lfo rate, amount, frequency, mix (v0.10 order)
    int more[5] = { 0, 0, 1, 100, 0 };                     // full drive: the level lamp must go red
    Op1fEffectBlockMore b;
    memset(&b, 0, sizeof b);
    b.block.bytes = 52; b.block.place = 3; b.block.frames = 64; b.block.left = left; b.block.right = right;
    b.block.values = values; b.block.on = 1; b.block.fresh = 1; b.block.state = state;
    b.more = more; b.more_count = 5;
    for (int i = 0; i < 50; ++i) {
        for (int k = 0; k < 64; ++k) { left[k] = (int)(0.5 * 2147483647.0 * sin((i * 64 + k) * 0.3)); right[k] = left[k] / 3; }
        ringmod_process(&b.block); b.block.fresh = 0;
    }
    CHECK(rm_level_led(lamp_peak[3]) == 3, "full DRIVE on a -6 dBFS sine: LEVEL lamp red (peak %.2f V)", lamp_peak[3] / 65536.0);
    int ok = 1, differ = 0; for (int k = 0; k < 64; ++k) { if (left[k] == 0 || right[k] == 0) ok = 0; if (left[k] != right[k]) differ = 1; }
    CHECK(ok && differ, "both sides processed in place, each its own");
    CHECK(heard[3] == HEARD_INT, "source INT: the oscillator");
    b.block.bytes = 44;                                   // a level-8 block: the more values' starts are used
    more[3] = 0;
    b.block.fresh = 1;
    for (int i = 0; i < 40; ++i) {
        for (int k = 0; k < 64; ++k) left[k] = right[k] = (int)(0.5 * 2147483647.0 * sin((i * 64 + k) * 0.3));
        ringmod_process(&b.block); b.block.fresh = 0;
    }
    CHECK(rm_level_led(lamp_peak[3]) == 2, "older block: drive at its start (30), lamp amber (peak %.2f V)", lamp_peak[3] / 65536.0);
    b.block.state = 0;
    for (int k = 0; k < 64; ++k) left[k] = 12345;
    ringmod_process(&b.block);
    CHECK(left[0] == 12345, "no working memory: the sound goes by untouched");

    printf("2. the carrier from the live input\n");
    b.block.bytes = 52; b.block.state = state; b.block.fresh = 1; more[3] = 0; more[4] = SOURCE_EXT;
    for (int k = 0; k < 128; ++k) fake_block[k] = (int)(0.5 * 2147483647.0 * sin(k * 0.2));
    fake_route = 0; fake_kind = 0;
    for (int k = 0; k < 64; ++k) left[k] = right[k] = (int)(0.3 * 2147483647.0);
    ringmod_process(&b.block);
    CHECK(heard[3] == HEARD_EXT, "the mic: the live input is the carrier");
    fake_route = 2; ringmod_process(&b.block);
    CHECK(heard[3] == HEARD_EXT, "the mic with the route word at 2 (as on the unit after radio): still the carrier (v0.10)");
    fake_kind = 1; ringmod_process(&b.block);
    CHECK(heard[3] == HEARD_EXT, "line in: the carrier");
    int radio_ok = 1;
    for (unsigned kd = 2; kd <= 5; ++kd) { fake_kind = kd; ringmod_process(&b.block); if (heard[3] != HEARD_NO_INPUT) radio_ok = 0; }
    CHECK(radio_ok, "radio, USB, resampling, unknown: not used, the oscillator plays (the page shows the crossed socket)");
    fake_route = 0; fake_kind = 0; more[4] = 0;

    printf("3. shift + knob, the grey click, and FREQ's steps, on the page\n");
    Op1fFrame f; memset(&f, 0, sizeof f);
    f.bytes = 40; f.page = &op1f_card_ringmod; f.canvas = (void*)&f;
    ringmod_shown(3, OP1F_SHOWN_UP);
    Op1fInput e; memset(&e, 0, sizeof e);
    e.bytes = 40; e.what = OP1F_TURN; e.mine = 1; e.shift = 1;
    e.key = 3; e.turn = 1024 * 5; int took = ringmod_input(&e);              // red: drive +5
    e.key = 2; e.turn = -1024; ringmod_input(&e);                          // grey: range lo
    e.key = 0; e.turn = 1024; ringmod_input(&e);                           // blue: wave square
    e.key = 1; e.turn = 1024 * 120; ringmod_input(&e);                     // ochre: offset held at 100 (90 degrees)
    e.shift = 0; e.key = 0; e.turn = 1024; int passed = ringmod_input(&e);  // no shift, blue: the unit's knob
    e.key = 3; int passed2 = ringmod_input(&e);                             // no shift, red (MIX): the unit's knob
    frame(&f);
    CHECK(took == 1 && passed == 0 && passed2 == 0, "shift turns taken, plain blue / ochre / red turns left to the unit");
    CHECK(more_v[MORE_DRIVE] == 35 && more_v[MORE_RANGE] == 0 && more_v[MORE_WAVE] == 1 && more_v[MORE_OFFSET] == 100,
          "shift + red drive 30->35, + grey range lo, + blue wave square, + ochre offset held at 100 (%d %d %d %d)", more_v[0], more_v[1], more_v[2], more_v[3]);
    more_v[MORE_RANGE] = 1;
    // FREQ (grey, no shift): ours, the step by the detents of the last 100 ms
    {
        knob[KNOB_FREQ] = 4000; param_sets = 0;
        e.shift = 0; e.key = 2; e.turn = 1024; int t = ringmod_input(&e);
        for (int i = 0; i < 12; ++i) frame(&f);                               // 16 ms a frame: the window empties
        int slow1 = knob[KNOB_FREQ];
        for (int k = 0; k < 4; ++k) { ringmod_input(&e); for (int i = 0; i < 8; ++i) frame(&f); }   // a detent every 128 ms
        int slow5 = knob[KNOB_FREQ];
        CHECK(t == 1 && slow1 == 4005 && slow5 == 4025, "grey turned slowly: 5 steps (about 5 cents) a detent (%d, %d)", slow1, slow5);
        for (int i = 0; i < 12; ++i) frame(&f);
        e.turn = 1024 * 6; ringmod_input(&e); frame(&f);                       // 6 detents in one frame
        int fast = knob[KNOB_FREQ];
        CHECK(fast == 4025 + 6 * FREQ_STEP[6], "6 detents at once: %d steps each (%d)", FREQ_STEP[6], fast);
        for (int k = 0; k < 6; ++k) { e.turn = 1024 * 3; ringmod_input(&e); frame(&f); }   // a fast spin
        CHECK(knob[KNOB_FREQ] - fast >= 6 * 3 * 120, "a fast spin: 200 steps a detent at most, %d steps for 18 detents", knob[KNOB_FREQ] - fast);
        for (int i = 0; i < 12; ++i) frame(&f);
        int before = knob[KNOB_FREQ];
        e.turn = -1024; ringmod_input(&e); frame(&f);
        CHECK(knob[KNOB_FREQ] == before - 5, "back slowly the other way: 5 steps (%d)", knob[KNOB_FREQ] - before);
        e.turn = 1024 * 400; ringmod_input(&e); frame(&f);
        CHECK(knob[KNOB_FREQ] == 8000, "held at the top, 8000 (%d)", knob[KNOB_FREQ]);
        e.turn = 1023; ringmod_input(&e); frame(&f); int part = knob[KNOB_FREQ];
        CHECK(part == 8000, "less than a detent: nothing yet");
        ringmod_shown(3, 0); e.turn = 1024 * 3; e.mine = 1; ringmod_input(&e); frame(&f);
        ringmod_shown(3, OP1F_SHOWN_UP); int sets = param_sets; frame(&f);
        CHECK(param_sets == sets, "turns made while the page was down are not applied later");
        e.mine = 1; knob[KNOB_FREQ] = 4000;
        // v0.10: the value read back a step low (v0.9's log: 2302 set, 2301 heard): slow turns stay 5 steps
        round_down = 1; e.turn = 1024;
        for (int i = 0; i < 12; ++i) frame(&f);
        ringmod_input(&e); for (int i = 0; i < 8; ++i) frame(&f);
        int a1 = freq_set[3];
        for (int k = 0; k < 4; ++k) { ringmod_input(&e); for (int i = 0; i < 8; ++i) frame(&f); }
        CHECK(freq_set[3] - a1 == 20, "FREQ read back a step low: 4 slow detents still move 20 steps (%d)", freq_set[3] - a1);
        round_down = 0; knob[KNOB_FREQ] = 4000;
    }
    memset(&e, 0, sizeof e); e.bytes = 40; e.mine = 1; e.key = KEY_CLICK_FREQ; e.what = OP1F_DOWN;
    int c1 = ringmod_input(&e); e.what = OP1F_UP; int c2 = ringmod_input(&e);
    frame(&f);
    CHECK(c1 && c2 && more_v[4] == SOURCE_EXT, "grey click (key 56, the FREQ knob's): source EXT");
    e.what = OP1F_DOWN; ringmod_input(&e); e.what = OP1F_UP; ringmod_input(&e);
    frame(&f);
    CHECK(more_v[4] == SOURCE_INT, "grey click again: source INT");
    e.key = 57; e.what = OP1F_DOWN; int r57 = ringmod_input(&e); e.what = OP1F_UP; ringmod_input(&e); frame(&f);
    CHECK(r57 == 0 && more_v[4] == SOURCE_INT, "the red click (57) is the unit's again");
    e.key = KEY_CLICK_FREQ;
    e.mine = 0; e.what = OP1F_DOWN;
    CHECK(ringmod_input(&e) == 0, "the grey click off the page stays the unit's");
    e.mine = 1; e.what = OP1F_DOWN; e.key = 12; int k12 = ringmod_input(&e);
    frame(&f);
    CHECK(k12 == 0 && strange_key == 12, "a key the page does not know (12) goes on to the unit and is logged");

    printf("4. the page\n");
    knob[KNOB_FREQ] = 8000; more_v[MORE_RANGE] = 1; knob[KNOB_RATE] = 0; knob[KNOB_MIX] = 75; knob[KNOB_AMOUNT] = 40; more_v[MORE_OFFSET] = 25;
    more_v[MORE_DRIVE] = 0;
    lamp_lfo[3] = 20000; heard[3] = HEARD_INT; lamp_peak[3] = 80000;
    for (int i = 0; i < 40; ++i) frame(&f);                                  // the eye opens over a few frames
    { int base = 3 + ((75 * 4 * 656 + 32768) >> 16), heat = carrier_heat(rm_carrier_tenths(&(lo_v = (RmValues){ 8000, 75, 0, 40, 0, 1, 0, 0 }, lo_v)));
      CHECK(heat > 200 && eye.open == base + (((OPEN_TOP - base) * heat + 128) >> 8), "the lids open to MIX's stage, wider near the top of FREQ (%d, heat %d)", eye.open, heat); }
    printf("     painted: %s\n", said.c_str());
    CHECK(!name_shows(), "the base's name of the effect (rows 12 to 32) is covered");
    CHECK(has("<FREQ>") && (has("4.0k") || has("3.9k")), "FREQUENCY 8000 on HI shows about 4 kHz");
    CHECK(has("<LFO RATE>") && has("0.1"), "LFO RATE 0 shows 0.1 Hz");
    CHECK(has("<AMOUNT>") && has("40") && has("<MIX>"), "amount as a number, mix as the bar");
    CHECK(said.find("<LFO RATE>") < said.find("<FREQ>") && said.find("<FREQ>") < said.find("<AMOUNT>") && said.find("<AMOUNT>") < said.find("<MIX>"),
          "corners (v0.10, as v0.7): LFO RATE top left, FREQ top right, AMOUNT bottom left, MIX bar bottom right");
    CHECK(fb[RMP_BAR_TOP + (RMP_BAR_LINES - 1) * RMP_BAR_PITCH][RMP_BAR_X + 2] != DARK && fb[RMP_BAR_TOP][RMP_BAR_X + 2] == DARK,
          "MIX 75: the bottom right bar lit from its bottom, not to its top");
    CHECK(icons() == 0, "source INT: no icon");
    CHECK(value_colour("<FREQ>") == RME_PAL[RME_LID] && RME_PAL[RME_LID] == E565(0xd4, 0x00, 0x0c), "FREQ value in the lids' red #d4000c");
    CHECK(value_colour("<AMOUNT>") == RME_PAL[RME_DISC] && RME_PAL[RME_DISC] == E565(0xff, 0x13, 0x13), "AMOUNT value in the centre disc's red #ff1313");
    CHECK(last_disc == ((40 * (RME_DISCS - 1) * 656 + 32768) >> 16), "the red disc's size follows AMOUNT (40: size %d of %d)", last_disc, RME_DISCS - 1);
    // (a frame where the lids are shut by a blink paints no iris: take the next open one)
    knob[KNOB_AMOUNT] = 0; do frame(&f); while (eye.stage == 0); int d0 = last_disc;
    knob[KNOB_AMOUNT] = 100; do frame(&f); while (eye.stage == 0); int d1 = last_disc; knob[KNOB_AMOUNT] = 40;
    CHECK(d0 == 0 && d1 == RME_DISCS - 1, "AMOUNT 0: the smallest disc (a dot); 100: the largest (%d, %d)", d0, d1);
    lamp_lfo[3] = -32767; do frame(&f); while (eye.stage == 0); int s0 = last_slit; unsigned dim = value_colour("<LFO RATE>");
    lamp_lfo[3] = 32767; do frame(&f); while (eye.stage == 0); int s1 = last_slit; unsigned bright = value_colour("<LFO RATE>");
    CHECK(s0 == 0 && s1 == RME_SLITS - 1, "the slit breathes with the LFO: narrowest at its bottom, widest at its top (%d, %d)", s0, s1);
    CHECK(dim == RME_PAL[RME_SLIT] && bright != dim && RME_PAL[RME_SLIT] == E565(0xad, 0x28, 0xdb), "LFO RATE value in the slit's violet, brighter as it widens");
    save("page_knobs.ppm");
    // the blink: count the blinks (the lids leaving their MIX stage) over 3 seconds of frames, at 2 Hz and at 4 kHz
    {
        RmValues lo = { 0, 75, 0, 40, 0, 0, 0, 0 };
        int fk = 0; while (fk < 8000 && rm_carrier_tenths(&(lo.freq = fk, lo)) < 20u) fk += 1;   // the LO knob for about 2 Hz
        knob[KNOB_FREQ] = fk; more_v[MORE_RANGE] = 0;
        int blinks = 0, was_open = 1;
        for (int i = 0; i < 188; ++i) { frame(&f); int open = eye.stage == eye.open; if (was_open && !open) ++blinks; was_open = open; }
        u32 hz10 = rm_carrier_tenths(&lo);
        CHECK(blinks >= 5 && blinks <= 7, "carrier %u.%u Hz: %d blinks in 3 s (its own rate)", hz10 / 10, hz10 % 10, blinks);
        knob[KNOB_FREQ] = 8000; more_v[MORE_RANGE] = 1;
        blinks = 0; was_open = 1;
        int saved = 0;
        for (int i = 0; i < 188; ++i) { frame(&f); int open = eye.stage == eye.open; if (was_open && !open) ++blinks; was_open = open; }
        CHECK(blinks == 0 && eye.open == OPEN_TOP && eye.stage == OPEN_TOP, "carrier about 4 kHz: no blink, wide open (%d blinks, stage %d)", blinks, eye.stage);
        CHECK(bloody(fb[RME_Y + 40][RME_X + 30]), "carrier about 4 kHz: the inside is blood (%04x)", fb[RME_Y + 40][RME_X + 30]);
        CHECK(bloody(fb[RME_Y + RME_ICY + 6][RME_X + RME_ICX + 2]), "...also round the ring, inside the iris picture's square (%04x)", fb[RME_Y + RME_ICY + 6][RME_X + RME_ICX + 2]);
        save("page_blood.ppm");
        RmValues mid = { 0, 75, 0, 40, 0, 1, 0, 0 };
        int fm = 0; while (fm < 8000 && rm_carrier_tenths(&(mid.freq = fm, mid)) < 1000u) fm += 8;   // about 100 Hz
        knob[KNOB_FREQ] = fm;
        blinks = 0; was_open = 1;
        for (int i = 0; i < 188; ++i) { frame(&f); int open = eye.stage == eye.open; if (was_open && !open) ++blinks; was_open = open; }
        CHECK(blinks >= 2 && blinks <= 5 && fb[RME_Y + 40][RME_X + 30] == RME_PAL[RME_INSIDE], "carrier about 100 Hz: slower blinks (%d in 3 s), the inside still dark", blinks);
        knob[KNOB_FREQ] = 1500; more_v[MORE_RANGE] = 1;                       // about 60 Hz: still blinking
        blinks = 0; was_open = 1; saved = 0;
        for (int i = 0; i < 188; ++i) {
            frame(&f); int open = eye.stage == eye.open; if (was_open && !open) ++blinks; was_open = open;
            if (!saved && eye.stage > 0 && eye.stage <= eye.open - 3) { save("page_blink.ppm"); saved = 1; }   // half shut
        }
        CHECK(blinks >= 4, "carrier about 60 Hz: blinks (%d in 3 s)", blinks);
    }
    knob[KNOB_FREQ] = 4800;
    lamp_peak[3] = 200000; lamp_lfo[3] = -30000; knob[KNOB_MIX] = 100;       // LEVEL red
    for (int i = 0; i < 40; ++i) frame(&f);
    save("page_hot.ppm");
    f.shift = 1; frame(&f); save("page_shift.ppm");
    printf("     with shift: %s\n", said.c_str());
    CHECK(value_colour("<OFFSET>") == WHITE, "OFFSET value stays white");
    CHECK(has("<DRIVE> 0.0dB"), "v0.11: DRIVE 0 shown as 0.0dB (bottom right, in place of the bar)");
    more_v[MORE_DRIVE] = 100; frame(&f);
    CHECK(has("<DRIVE> 30.7dB") && value_colour("<DRIVE>") == RME_PAL[RME_DISC], "v0.11: DRIVE 100 shown as 30.7dB (the stage's gain), in the lightning's red");
    more_v[MORE_DRIVE] = 50; frame(&f);
    CHECK(has("<DRIVE> 12.1dB"), "v0.11: DRIVE 50 shown as 12.1dB (audio taper: gain 1 + 50k x 0.0909 / 1.5k = 4.03)");
    more_v[MORE_DRIVE] = 0;
    CHECK(has("<RANGE>") && has("HI") && !has("<HI>") && has("<WAVE>") && has("[SQR]") && !has("<SQR>") && has("<OFFSET>") && has("25%") && has("<DRIVE>"),
          "with shift: wave (a square drawn), range (HI in the numerals' size), offset, drive");
    more_v[MORE_WAVE] = 0; more_v[MORE_RANGE] = 0; frame(&f);
    CHECK(has("[SINE]") && has("LO"), "with shift: a sine drawn, LO in the numerals' size");
    save("page_shift_sine_lo.ppm");
    more_v[MORE_WAVE] = 1; more_v[MORE_RANGE] = 1;
    CHECK(said.find("<WAVE>") < said.find("<RANGE>") && said.find("<OFFSET>") < said.find("<DRIVE>"), "with shift: WAVE top left, RANGE top right, OFFSET bottom left, DRIVE bottom right");
    f.shift = 0;
    more_v[4] = SOURCE_EXT; heard[3] = HEARD_NO_INPUT; frame(&f); save("page_no_input.ppm");
    CHECK(has("{CLOSED:red}") && icons() == 1 && !has("INPUT>"), "EXT without the input: a crossed socket in red, no words");
    heard[3] = HEARD_EXT;
    static const struct { unsigned kind, headset; const char* icon; } KINDS[] = {
        { 0, 0, "{MIC}" }, { 0, 1, "{HEADSET}" }, { 1, 0, "{LINE}" }, { 2, 0, "{CLOSED:red}" }, { 3, 0, "{CLOSED:red}" }, { 4, 0, "{CLOSED:red}" }, { 9, 0, "{CLOSED:red}" } };
    int kinds_ok = 1;
    for (unsigned i = 0; i < sizeof KINDS / sizeof KINDS[0]; ++i) {
        fake_kind = KINDS[i].kind; fake_headset = (unsigned char)KINDS[i].headset; frame(&f);
        if (!has(KINDS[i].icon) || icons() != 1) { kinds_ok = 0; printf("     kind %u headset %u: %s\n", KINDS[i].kind, KINDS[i].headset, said.c_str()); }
        if (i == 0) save("page_ext_mic.ppm");
        if (i == 2) save("page_ext_line.ppm");
    }
    CHECK(kinds_ok, "EXT: mic, headset, line icons; radio, USB, resampling, unknown: the red crossed socket (v0.10)");
    fake_kind = 0; fake_headset = 0;
    heard[3] = HEARD_INT; frame(&f);
    CHECK(icons() == 0, "EXT chosen but the sound not yet heard with it: no icon");
    heard[3] = HEARD_EXT;
    ringmod_shown(3, OP1F_SHOWN_UP | OP1F_SHOWN_OFF);
    for (int i = 0; i < 60; ++i) frame(&f);
    { int st = eye.stage; int still = 1; for (int i = 0; i < 60; ++i) { frame(&f); if (eye.stage != st) still = 0; }
      CHECK(!has("<OFF>") && still && eye.stage == eye.open && eye.open >= 3, "switched off: no OFF word of ours (the unit's popup says it); the eye open as MIX sets it, still (stage %d)", eye.stage); }
    { unsigned lid = RME_PAL[RME_LID];
      unsigned half = (((lid >> 11) >> 1) << 11) | (((((lid >> 5) & 63u)) >> 1) << 5) | ((lid & 31u) >> 1);
      CHECK(value_colour("<FREQ>") == half, "switched off: the page at half brightness (FREQ's value %04x, its red halved %04x)", value_colour("<FREQ>"), half); }
    CHECK(icons() == 0, "switched off: no icon, even with EXT");
    save("page_off.ppm");


    printf("5. the lightning: follows the sound coming in (v0.9)\n");
    ringmod_shown(3, OP1F_SHOWN_UP); more_v[4] = SOURCE_INT; heard[3] = HEARD_INT; knob[KNOB_MIX] = 100; knob[KNOB_FREQ] = 4800;
    for (int i = 0; i < 40; ++i) { lamp_hit[3] = 0; frame(&f); }
    more_v[MORE_DRIVE] = 0;
    int any = 0;
    for (int i = 0; i < 100; ++i) { lamp_hit[3] = 200000; frame(&f); any |= bolt_calls; }
    CHECK(!any && eye.phase == STRIKE_IDLE, "DRIVE 0: no lightning, even with a loud input");
    more_v[MORE_DRIVE] = 100;
    for (int i = 0; i < 40; ++i) { lamp_hit[3] = 0; frame(&f); }
    for (int i = 0; i < 40; ++i) { lamp_hit[3] = 0; frame(&f); any |= bolt_calls; }
    CHECK(!any && eye.phase == STRIKE_IDLE, "silence: no lightning, even at DRIVE 100");
    lamp_hit[3] = 200000; frame(&f);
    CHECK(eye.phase == STRIKE_LIVE && bolt_calls > 0, "a loud hit at DRIVE 100: the strike is there in the same frame");
    int grew = 1, last = eye.grown, max_calls = 0, max_pixels = 0, frames_to_full = -1;
    bolt_on_icon = 0;
    for (int i = 0; i < RMB_LONGEST; ++i) {
        lamp_hit[3] = 200000; frame(&f);
        if (eye.grown < last) grew = 0;
        last = eye.grown;
        if (frames_to_full < 0 && eye.grown >= RMB_LONGEST) frames_to_full = i + 2;
        if (mask_calls > max_calls) max_calls = mask_calls;
        if (mask_pixels > max_pixels) max_pixels = mask_pixels;
    }
    int nb = 0; for (int b2 = 0; b2 < RMB_BOLTS; ++b2) nb += (eye.bolts >> b2) & 1u;
    CHECK(grew && frames_to_full > 0 && frames_to_full <= (RMB_LONGEST + 1) / 2 + 1, "held loud: it grows 2 chunks a frame, full in %d frames", frames_to_full);
    CHECK(nb == RMB_BOLTS && bolt_at_edge > 0, "at the most (DRIVE 100, red level): all %d bolts, reaching the screen's edges", nb);
    CHECK(said.find('~') != std::string::npos && said.find('~') < said.find('<'), "the bolts are painted before the values");
    CHECK(bolt_on_icon == 0, "no bolt comes near the input icon's place");
    save("page_lightning.ppm");
    printf("     the busiest frame: %d op1f_paint_mask calls, %d pixels in their boxes (all of the page)\n", max_calls, max_pixels);
    int frames_left = 0, shrank = 1; last = eye.grown;
    while (eye.phase != STRIKE_IDLE && frames_left < 400) { lamp_hit[3] = 0; frame(&f); ++frames_left; if (eye.grown > last) shrank = 0; last = eye.grown; }
    CHECK(eye.phase == STRIKE_IDLE && shrank && frames_left <= 12, "the input gone: the bolts draw back and fade within %d frames (at most 12)", frames_left);
    for (int i = 0; i < 10; ++i) { lamp_hit[3] = 20000; frame(&f); }            // a steady green level
    nb = 0; for (int b2 = 0; b2 < RMB_BOLTS; ++b2) nb += (eye.bolts >> b2) & 1u;
    CHECK(eye.phase == STRIKE_LIVE && nb >= 2 && nb <= 5 && eye.grown < RMB_LONGEST && bolt_at_edge == 0,
          "DRIVE 100, a green level: a few bolts (%d), not to the edges (%d chunks)", nb, eye.grown);
    save("page_lightning_green.ppm");
    for (int i = 0; i < 5; ++i) { lamp_hit[3] = 200000; frame(&f); }            // louder: more and farther
    int nb2 = 0; for (int b2 = 0; b2 < RMB_BOLTS; ++b2) nb2 += (eye.bolts >> b2) & 1u;
    CHECK(nb2 > nb, "louder: more bolts at once (%d -> %d)", nb, nb2);
    ringmod_shown(3, OP1F_SHOWN_UP | OP1F_SHOWN_OFF);
    for (int i = 0; i < 16; ++i) { lamp_hit[3] = 200000; frame(&f); }
    CHECK(eye.phase == STRIKE_IDLE && bolt_calls == 0, "switched off during a strike: it fades out");
    any = 0; for (int i = 0; i < 100; ++i) { lamp_hit[3] = 200000; frame(&f); any |= bolt_calls; }
    CHECK(!any, "switched off: no strike");
    ringmod_shown(3, OP1F_SHOWN_UP);

    printf("6. the log's tests (v0.9)\n");
    {
        Op1fInput e2; memset(&e2, 0, sizeof e2); e2.bytes = 40; e2.what = OP1F_TURN; e2.mine = 1; e2.key = 2; e2.turn = 1024;
        lat.said = 0; freq_heard[3] = 0;
        ringmod_input(&e2); frame(&f);
        CHECK(lat.armed == 1, "a FREQ turn arms the latency test");
        for (int i = 0; i < 3; ++i) frame(&f);
        freq_heard[3] = knob[KNOB_FREQ]; frame(&f);
        CHECK(lat.armed == 0 && lat.said == 1, "the sound got the value: one line with the time");
        ringmod_input(&e2); frame(&f);
        for (int i = 0; i < 200; ++i) frame(&f);
        CHECK(lat.armed == 0 && lat.said == 2, "never got it: a line after 3 s");
        // the input block's peak is read while EXT is asked, even with the route word not 0
        static unsigned char st2[1024]; memset(st2, 0, sizeof st2);
        int l2[64], r2[64], vals[4] = { 500, 0, 4000, 100 }, mo[5] = { 0, 0, 1, 30, SOURCE_EXT };
        Op1fEffectBlockMore b2; memset(&b2, 0, sizeof b2);
        b2.block.bytes = 52; b2.block.place = 3; b2.block.frames = 64; b2.block.left = l2; b2.block.right = r2;
        b2.block.values = vals; b2.block.on = 1; b2.block.fresh = 1; b2.block.state = st2; b2.more = mo; b2.more_count = 5;
        for (int k = 0; k < 64; ++k) l2[k] = r2[k] = 0;
        for (int k = 0; k < 128; ++k) fake_block[k] = k == 7 ? -(1 << 30) : 0;
        fake_kind = 2; ext_peak[3] = 0;
        ringmod_process(&b2.block);
        CHECK(heard[3] == HEARD_NO_INPUT && ext_peak[3] == 16384, "radio: the oscillator plays, but the block's peak is noted (%d)", ext_peak[3]);
        fake_kind = 0;
    }


    printf("7. v0.11 BETA: the LFO's tempo lock, its clicks, PHASE RST, Hz on the page\n");
    {
        for (int i = 5; i < 9; ++i) more_v[i] = i == MORE_DIV ? RM_DIV_START : 0;
        ringmod_shown(3, OP1F_SHOWN_UP); f.shift = 0;
        knob[KNOB_RATE] = 1000; knob[KNOB_FREQ] = 8000; more_v[MORE_RANGE] = 1; frame(&f);
        CHECK(has("<LFO RATE> 24.9Hz"), "LFO RATE 1000 shown as 24.9Hz, as v0.10 showed 24.9 (%s)", said.c_str());
        CHECK(has("kHz"), "FREQ at the top of HI shown in kHz (%s)", said.c_str());
        knob[KNOB_RATE] = 0; knob[KNOB_FREQ] = 4000; frame(&f);
        CHECK(has("<LFO RATE> 0.1Hz"), "LFO RATE 0 shown as 0.1Hz");
        knob[KNOB_RATE] = 500;
        Op1fInput c; memset(&c, 0, sizeof c); c.bytes = 40; c.mine = 1;
        // unlocked: a plain blue turn and an ochre click are the unit's
        frame(&f);
        c.what = OP1F_TURN; c.key = KNOB_RATE; c.turn = 1024; int t0 = ringmod_input(&c);
        c.what = OP1F_DOWN; c.key = KEY_CLICK_AMOUNT; c.turn = 0; int o0 = ringmod_input(&c);
        c.what = OP1F_UP; int o0u = ringmod_input(&c);
        frame(&f);
        CHECK(t0 == 0 && o0 == 0 && o0u == 0 && more_v[MORE_GROUP] == 0, "unlocked: blue turns and the ochre click stay the unit's");
        // the blue click locks
        c.what = OP1F_DOWN; c.key = KEY_CLICK_RATE; int b0 = ringmod_input(&c);
        c.what = OP1F_UP; int b0u = ringmod_input(&c);
        frame(&f);
        CHECK(b0 == 1 && b0u == 1 && more_v[MORE_LOCK] == 1 && lock_shown == 1, "blue click (key 54): locked (its down and up taken)");
        CHECK(has("<LFO RATE> 1/4 <"), "locked: LFO RATE shows the division, 1/4 (%s)", said.c_str());
        // locked: blue turns step the divisions, a detent each, clockwise faster, held at 1/1 and 1/64
        c.what = OP1F_TURN; c.key = KNOB_RATE; c.turn = 1024; int t1 = ringmod_input(&c); frame(&f);
        CHECK(t1 == 1 && more_v[MORE_DIV] == 3 && knob[KNOB_RATE] == 500, "locked: a blue detent clockwise -> 1/8, the knob's own value untouched");
        c.turn = -1024 * 9; ringmod_input(&c); frame(&f);
        CHECK(more_v[MORE_DIV] == 0 && has("<LFO RATE> 1/1"), "held at 1 bar (1/1)");
        c.turn = 1024 * 20; ringmod_input(&c); frame(&f);
        CHECK(more_v[MORE_DIV] == 6, "held at 1/64");
        c.turn = -512; ringmod_input(&c); frame(&f);
        CHECK(more_v[MORE_DIV] == 6, "half a detent: nothing yet");
        c.turn = -512; ringmod_input(&c); frame(&f);
        CHECK(more_v[MORE_DIV] == 5, "the other half: one division slower (1/32)");
        more_v[MORE_DIV] = 4;
        // the ochre click while locked: normal -> dotted -> triplet -> normal
        c.what = OP1F_DOWN; c.key = KEY_CLICK_AMOUNT; int o1 = ringmod_input(&c); c.what = OP1F_UP; ringmod_input(&c); frame(&f);
        CHECK(o1 == 1 && more_v[MORE_GROUP] == RM_GROUP_DOTTED && has("<LFO RATE> 1/16."), "ochre click (key 55), locked: dotted, 1/16. (%s)", said.c_str());
        c.what = OP1F_DOWN; ringmod_input(&c); c.what = OP1F_UP; ringmod_input(&c); frame(&f);
        CHECK(more_v[MORE_GROUP] == RM_GROUP_TRIPLET && has("<LFO RATE> 1/16T"), "again: triplet, 1/16T");
        c.what = OP1F_DOWN; ringmod_input(&c); c.what = OP1F_UP; ringmod_input(&c); frame(&f);
        CHECK(more_v[MORE_GROUP] == RM_GROUP_NORMAL, "again: normal");
        // a division faster than the LFO can go: the page shows the one that plays
        lamp_div[3] = 3; lamp_seen[3] = 1; frame(&f);
        CHECK(has("<LFO RATE> 1/8"), "the page shows the division that plays (the sound's: 1/8 for 1/16 past 25 Hz)");
        lamp_div[3] = -1; frame(&f);
        CHECK(has("<LFO RATE> 1/16"), "no division from the sound (no tempo): the asked one");
        // shift + blue click: PHASE RST, FREE <-> NOTES, shown beside the wave: white while locked, dim while free
        c.what = OP1F_DOWN_SHIFT; c.key = KEY_CLICK_RATE; int p1 = ringmod_input(&c); c.what = OP1F_UP; ringmod_input(&c);
        f.shift = 1; frame(&f);
        CHECK(p1 == 1 && more_v[MORE_PHASE] == RM_PHASE_NOTES && more_v[MORE_LOCK] == 1, "shift + blue click: PHASE RST NOTES, the lock unchanged");
        CHECK(has("<WAVE>") && has("<PHASE>") && has("<NOTES>") && value_colour("<NOTES>") == 0x10000u, "shift page: PHASE RST's word NOTES beside the wave (%s)", said.c_str());
        save("page_v11_shift_locked.ppm");
        c.what = OP1F_DOWN; c.shift = 1; ringmod_input(&c); c.what = OP1F_UP; ringmod_input(&c); c.shift = 0; frame(&f);
        CHECK(more_v[MORE_PHASE] == RM_PHASE_FREE && has("<FREE>"), "shift held + blue click (a plain down with shift): back to FREE");
        f.shift = 0;
        frame(&f); save("page_v11_locked.ppm");
        // the blue click again frees the LFO; then blue turns are the unit's again
        c.what = OP1F_DOWN; c.key = KEY_CLICK_RATE; ringmod_input(&c); c.what = OP1F_UP; ringmod_input(&c); frame(&f);
        c.what = OP1F_TURN; c.key = KNOB_RATE; c.turn = 1024; int t2 = ringmod_input(&c);
        CHECK(more_v[MORE_LOCK] == 0 && lock_shown == 0 && t2 == 0 && has("Hz"), "blue click again: free, Hz shown, blue turns the unit's");
        // clicks made while the page is not up are not applied later
        ringmod_shown(3, 0); frame(&f);
        c.what = OP1F_DOWN; c.key = KEY_CLICK_RATE; ringmod_input(&c); c.what = OP1F_UP; ringmod_input(&c);
        frame(&f); ringmod_shown(3, OP1F_SHOWN_UP); frame(&f);
        CHECK(more_v[MORE_LOCK] == 0, "a click while the page is not up is not applied when it comes back");
        // the sound: the lock's division and the tempo reach the block
        static unsigned char st3[1024]; memset(st3, 0, sizeof st3);
        int l3[64], r3[64], vals[4] = { 500, 50, 4000, 100 }, mo[9] = { 0, 0, 1, 30, 0, 1, 6, 0, 0 };
        Op1fEffectBlockMore b3; memset(&b3, 0, sizeof b3);
        b3.block.bytes = 52; b3.block.place = 4; b3.block.frames = 64; b3.block.left = l3; b3.block.right = r3;
        b3.block.values = vals; b3.block.on = 1; b3.block.fresh = 1; b3.block.state = st3; b3.more = mo; b3.more_count = 9;
        b3.block.period = 60211200u;                       // 120 beats a minute: a beat 22,050 samples
        for (int k = 0; k < 64; ++k) l3[k] = r3[k] = 0;
        ringmod_process(&b3.block); b3.block.fresh = 0;
        CHECK(lamp_div[4] == 5, "120 BPM, 1/64 asked (1,378 samples, faster than 25 Hz): 1/32 plays (%d)", lamp_div[4]);
        b3.block.period = 0; ringmod_process(&b3.block);
        CHECK(lamp_div[4] == -1, "no tempo (period 0): the LFO runs free");
        b3.more_count = 5; b3.block.period = 60211200u; ringmod_process(&b3.block);
        CHECK(lamp_div[4] == -1, "a sound with only v0.10's five more values: free (the lock's start)");
        // NOTES: a note begun on the synth reaches the places 0..7, the drum's 8..15, the master both
        Op1fNote n; memset(&n, 0, sizeof n); n.bytes = 24; n.what = OP1F_NOTE_BEGINS; n.host = 0;
        u32 a0 = notes_of(3), d0 = notes_of(9), m0 = notes_of(16);
        ringmod_note(&n); n.host = 1; ringmod_note(&n); ringmod_note(&n);
        n.what = OP1F_NOTE_ENDS; ringmod_note(&n);
        CHECK(notes_of(3) == a0 + 1 && notes_of(9) == d0 + 2 && notes_of(16) == m0 + 3, "notes heard: counted by instrument (ends not counted)");
        mo[5] = 1; mo[6] = 2; mo[8] = 1; b3.more_count = 9;
        for (int i = 0; i < 100; ++i) ringmod_process(&b3.block);
        RmState* rs = (RmState*)st3;
        u32 before = rs->l_phase;
        n.what = OP1F_NOTE_BEGINS; n.host = 0; ringmod_note(&n);
        ringmod_process(&b3.block);
        CHECK(rs->lk_ph == (64u << 8) && rs->l_phase < before, "NOTES: a note begun on the synth sets the locked LFO back to its cycle's start");
        more_v[MORE_LOCK] = 0; more_v[MORE_PHASE] = 0; more_v[MORE_DIV] = RM_DIV_START; more_v[MORE_GROUP] = 0;
    }
    printf("\n%s (%d failure%s)\n", fails ? "SOME CHECKS FAILED" : "ALL CHECKS PASSED", fails, fails == 1 ? "" : "s");
    return fails != 0;
}
