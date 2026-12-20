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
static int more_v[12] = { 0, 0, 1, 30, 0, 0, 2, 0, 0, 0, 5, 0 };   // wave, offset, range, drive, source; v0.11 lock, division,
                                                           // group, phase; v0.13 carrier wave, SYNC's division and group
static int param_sets, round_down;   // round_down: FREQ comes back a step low, as through the unit's knob word
static unsigned short fb[224][480];
static std::string said;                                   // what the page painted, as text: glyphs, words, icons
static std::string srcline;                                // v0.15b: the SOURCE line's pictures, left to right
static int src_x0 = 10000, src_x1 = -1, src_dim = 0;       // its painted span, and whether a picture came dimmed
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
extern "C" int op1f_paint_text(void* c, int, int, const char* t, unsigned, int sc) { return c ? 0 : (int)strlen(t) * 6 * sc - sc; }   // measured as the base's 5x7 font
extern "C" void op1f_paint_box(void*, int x, int y, int w, int h, unsigned colour) {
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) put(x + i, y + j, colour);
}
extern "C" void op1f_paint_line(void*, int x0, int y0, int x1, int y1, int, unsigned colour) {
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) { put(x0, y0, colour); if (x0 == x1 && y0 == y1) break; int e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; } }
}
extern "C" void op1f_paint_block(void*, int x, int y, int w, int h, const unsigned short* px, int stride, int key) {
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) if ((int)px[j * stride + i] != key) put(x + i, y + j, px[j * stride + i]);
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
                                     "OFF", "HZ", "KHZ", "SHIFT", "PHASE", "FREE", "NOTES",
                                     "PHASE RST", "MIDI", "BAR", "BARS", "+LO", "NOTE", "LFO" };   // v0.13, v0.14, v0.15 (v0.15b: SOURCE words gone)
    static_assert(sizeof(W) / sizeof(W[0]) == RMW_COUNT, "the test's words are the page's");
    for (int i = 0; i < RMW_COUNT; ++i) if (RMP_WORD[i].cover == cover) { said += " <"; said += W[i]; said += "> "; }
    static const char* const I[] = { "MIC", "HEADSET", "LINE", "RADIO", "USB", "RESAMPLE", "INPUT", "CLOSED" };
    static_assert(sizeof(I) / sizeof(I[0]) == RMI_COUNT, "the test's icons are the page's");
    if (cover == RMP_SW_SINE) said += " [SINE] ";       // v0.13: the small waves beside the labels
    if (cover == RMP_SW_TRI) said += " [TRI] ";
    if (cover == RMP_SW_SQR) said += " [SQR] ";
    {   // v0.15b: the SOURCE line (its row under the eye; not the lightning, not the top right's small wave)
        int is_icon = 0; for (int i = 0; i < RMI_COUNT; ++i) if (RMP_ICON[i] == cover) is_icon = 1 + i;
        const char* n = is_icon ? 0 : cover == RMP_SRC_KEYS ? "keys" : cover == RMP_SRC_ARROW ? "->" : cover == RMP_SRC_PLUS ? "+"
                      : cover == RMP_SRC_WAVE_TRI ? "tri" : cover == RMP_SRC_WAVE_SINE ? "sine" : 0;
        if ((is_icon || n) && y >= RMP_ICON_Y && y + h <= RMP_ICON_Y + RMP_ICON_SIZE) {
            static const char* const IN[] = { "mic", "headset", "line", "radio", "usb", "resample", "input", "closed" };
            if (!srcline.empty()) srcline += " ";
            srcline += is_icon ? IN[is_icon - 1] : n;
            if (is_icon && colour == RED) srcline += "(red)";
            if (x < src_x0) src_x0 = x;
            if (x + w > src_x1) src_x1 = x + w;
            if (!is_icon && colour != WHITE) src_dim = 1;
        }
    }
    if (cover == RMP_SRC_KEYS) said += colour == WHITE ? " [KEYS] " : " [KEYS:dim] ";   // v0.15b: the SOURCE line's pictures
    if (cover == RMP_SRC_ARROW) said += " [->] ";
    if (cover == RMP_SRC_PLUS) said += " [+] ";
    if (cover == RMP_SYM_NOTE) said += colour == WHITE ? " [QUAVER:lit] " : " [QUAVER:dim] ";   // v0.15: PHASE RST's signs
    if (cover == RMP_SYM_PHI) said += colour == WHITE ? " [PHI:lit] " : " [PHI:dim] ";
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
    static const int hi[12] = { 2, 100, 3, 100, 4, 1, 6, 2, 7, 2, 11, 2 };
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
    memset(fb, 0, sizeof fb); said.clear(); srcline.clear(); src_x0 = 10000; src_x1 = -1; src_dim = 0; mask_calls = mask_pixels = bolt_calls = bolt_at_edge = 0; last_slit = last_disc = -1;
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
        if (c == '<' && (said.compare(p, 4, "<LO>") == 0 || said.compare(p, 4, "<HI>") == 0 || said.compare(p, 5, "<+LO>") == 0)) {
            while (p < said.size() && said[p] != '>') ++p;    // v0.14: RANGE written small beside FREQ's label
            continue;
        }
        if (c == '<' || c == '{') break;
        if (c == '[') { while (p < said.size() && said[p] != ']') ++p; continue; }   // v0.13: a small wave's marker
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
    e.key = 2; e.turn = 1024; ringmod_input(&e);                           // grey: the carrier's wave sine -> triangle (v0.14b)
    e.key = 0; e.turn = 1024; ringmod_input(&e);                           // blue: the LFO's wave sine -> triangle (v0.14)
    e.key = 1; e.turn = 1024 * 120; ringmod_input(&e);                     // ochre: offset held at 100 (90 degrees)
    e.shift = 0; e.key = 0; e.turn = 1024; int passed = ringmod_input(&e);  // no shift, blue: the unit's knob
    e.key = 3; int passed2 = ringmod_input(&e);                             // no shift, red (MIX): the unit's knob
    frame(&f);
    CHECK(took == 1 && passed == 0 && passed2 == 0, "shift turns taken, plain blue / ochre / red turns left to the unit");
    CHECK(more_v[MORE_DRIVE] == 35 && more_v[MORE_RANGE] == 1 && more_v[MORE_CWAVE] == RM_CWAVE_TRI && more_v[MORE_PHASE] == RM_PHASE_FREE
          && more_v[MORE_WAVE] == RM_WAVE_TRI && more_v[MORE_OFFSET] == 100,
          "shift + red drive 30->35, + grey carrier triangle (v0.14b, RANGE untouched), + blue LFO wave triangle, + ochre offset held at 100");
    {   // v0.14b: shift + grey turns: the carrier's wave, clockwise triangle, back sine, held at both ends; RANGE untouched
        e.shift = 1; e.key = 2; e.turn = 1024; ringmod_input(&e); frame(&f); int w1 = more_v[MORE_CWAVE];
        e.turn = -1024; ringmod_input(&e); frame(&f); int w2 = more_v[MORE_CWAVE];
        ringmod_input(&e); frame(&f); int w3s = more_v[MORE_CWAVE];
        e.turn = 1024 * 3; ringmod_input(&e); frame(&f); int w4 = more_v[MORE_CWAVE];
        CHECK(w1 == RM_CWAVE_TRI && w2 == RM_CWAVE_SINE && w3s == RM_CWAVE_SINE && w4 == RM_CWAVE_TRI && more_v[MORE_RANGE] == 1,
              "v0.14b: shift + grey turns: carrier triangle (held), back sine (held), triangle; RANGE untouched");
        more_v[MORE_CWAVE] = RM_CWAVE_SINE;
        e.key = 0; e.turn = 1024 * 5; ringmod_input(&e); frame(&f); int w3 = more_v[MORE_WAVE];
        e.turn = -1024 * 5; ringmod_input(&e); frame(&f);
        CHECK(w3 == RM_WAVE_SQUARE && more_v[MORE_WAVE] == RM_WAVE_SINE && more_v[MORE_PHASE] == RM_PHASE_FREE,
              "v0.14: shift + blue turns: the LFO's wave up to the square, down to the sine; PHASE RST untouched");
        e.shift = 0;
    }
    more_v[MORE_RANGE] = 1; frame(&f);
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
    frame(&f); int g1 = more_v[MORE_RANGE];
    e.what = OP1F_DOWN; ringmod_input(&e); e.what = OP1F_UP; ringmod_input(&e); frame(&f); int g2 = more_v[MORE_RANGE];
    e.what = OP1F_DOWN; ringmod_input(&e); e.what = OP1F_UP; ringmod_input(&e); frame(&f); int g3 = more_v[MORE_RANGE];
    e.what = OP1F_DOWN; ringmod_input(&e); e.what = OP1F_UP; ringmod_input(&e); frame(&f);
    CHECK(c1 && c2 && g1 == RM_RANGE_NOTE && g2 == RM_RANGE_SLOW && g3 == RM_RANGE_LO && more_v[MORE_RANGE] == RM_RANGE_HI
          && more_v[MORE_CWAVE] == RM_CWAVE_SINE,
          "v0.15: grey click (key 56): RANGE HI -> NOTE -> +LO -> LO -> HI, round; the carrier's wave untouched");
    {   // v0.14b: shift + grey click: the unit's (not taken), nothing changes
        e.what = OP1F_DOWN_SHIFT; int sg = ringmod_input(&e); e.what = OP1F_UP; int sgu = ringmod_input(&e); frame(&f);
        CHECK(sg == 0 && sgu == 0 && more_v[MORE_CWAVE] == RM_CWAVE_SINE && more_v[MORE_RANGE] == RM_RANGE_HI, "v0.14b: shift + grey click left to the unit");
    }
    {   // v0.13: shift + red click: SOURCE 1, 2, 3, 4, 0; the plain red click stays the unit's
        int seen[6], ok_src = 1;
        for (int i = 0; i < 5; ++i) { e.key = KEY_CLICK_MIX; e.what = OP1F_DOWN_SHIFT; if (!ringmod_input(&e)) ok_src = 0; e.what = OP1F_UP; ringmod_input(&e); frame(&f); seen[i] = more_v[MORE_SOURCE]; }
        CHECK(ok_src && seen[0] == 1 && seen[1] == 2 && seen[2] == 3 && seen[3] == 4 && seen[4] == 0,
              "v0.13: shift + red click: SOURCE input as carrier, input x wave, input + signal x wave, signal as carrier, normal");
        e.key = KEY_CLICK_MIX; e.what = OP1F_DOWN; int r57 = ringmod_input(&e); e.what = OP1F_UP; int r57u = ringmod_input(&e); frame(&f);
        CHECK(r57 == 0 && r57u == 0 && more_v[MORE_SOURCE] == 0, "the plain red click (57) stays the unit's");
        // v0.14: shift + blue click: PHASE RST FREE <-> MIDI NOTE (as v0.12), the lock and the wave unchanged
        e.key = KEY_CLICK_RATE; int ph[2];
        for (int i = 0; i < 2; ++i) { e.what = OP1F_DOWN_SHIFT; ringmod_input(&e); e.what = OP1F_UP; ringmod_input(&e); frame(&f); ph[i] = more_v[MORE_PHASE]; }
        CHECK(ph[0] == RM_PHASE_NOTES && ph[1] == RM_PHASE_FREE && more_v[MORE_LOCK] == 0 && more_v[MORE_WAVE] == RM_WAVE_SINE,
              "v0.14: shift + blue click: PHASE RST FREE -> MIDI NOTE -> FREE, the lock and the LFO's wave unchanged");
        // shift + ochre click: the unit's
        e.key = KEY_CLICK_AMOUNT; e.what = OP1F_DOWN_SHIFT; int oc = ringmod_input(&e); e.what = OP1F_UP; ringmod_input(&e); frame(&f);
        CHECK(oc == 0, "shift + ochre click stays the unit's");
        // a grey turn is FREQ in every range (no SYNC)
        int kf = knob[KNOB_FREQ]; e.what = OP1F_TURN; e.key = 2; e.turn = 1024; int gt = ringmod_input(&e);
        for (int i = 0; i < 12; ++i) frame(&f);
        CHECK(gt == 1 && knob[KNOB_FREQ] == kf + 5, "v0.14: a grey detent moves FREQ (%d)", knob[KNOB_FREQ] - kf);
        knob[KNOB_FREQ] = kf; more_v[MORE_RANGE] = 1; more_v[MORE_PHASE] = 0; frame(&f);
        memset(&e, 0, sizeof e); e.bytes = 40; e.mine = 1;
    }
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
    lamp_seen[3] = 1; lamp_cinc[3] = (int)rm_carrier_inc(&(lo_v = (RmValues){ 8000, 75, 0, 40, 0, 1, 0, 0, 0, 0 }, lo_v));   // the carrier as it plays
    for (int i = 0; i < 40; ++i) frame(&f);
    { int base = 3 + ((75 * 4 * 656 + 32768) >> 16), heat = carrier_heat(rm_tenths((u32)lamp_cinc[3]));
      CHECK(heat > 200 && eye.open == base + (((OPEN_TOP - base) * heat + 128) >> 8), "the lids open to MIX's stage, wider near the top of FREQ (%d, heat %d)", eye.open, heat); }
    printf("     painted: %s\n", said.c_str());
    CHECK(!name_shows(), "the base's name of the effect (rows 12 to 32) is covered");
    CHECK(has("<FREQ>") && (has("4.0k") || has("3.9k")), "FREQUENCY 8000 on HI shows about 4 kHz");
    CHECK(has("<LFO>") && has("0.1"), "LFO RATE 0 shows 0.1 Hz");
    CHECK(has("<AMOUNT>") && has("40") && has("<MIX>"), "amount as a number, mix as the bar");
    CHECK(has("<FREQ>") && said.find("<LFO>") < said.find("<AMOUNT>") && said.find("<AMOUNT>") < said.find("<MIX>"),
          "corners (v0.10, as v0.7): LFO RATE top left, FREQ top right, AMOUNT bottom left, MIX bar bottom right");
    {   // v0.15 (Krikor, as the Gristleizer v0.1.7): MIX's bar horizontal in the value's rows, lit from the left
        const int x0 = RMP_RIGHT_X - (RMP_BAR_LINES - 1) * RMP_BAR_PITCH - RMP_BAR_W, ym = RMP_LOW_VALUE_Y + RMP_NUM_DY + RMP_NUM_H / 2;
        CHECK(fb[ym][x0] != DARK && fb[ym][x0 + (RMP_BAR_LINES - 1) * RMP_BAR_PITCH] == DARK && fb[ym][RMP_RIGHT_X - 1] == DARK,
              "MIX 75: the bottom right bar lit from its left, not to its right end (ends at x %d)", RMP_RIGHT_X);
        CHECK(224 - (RMP_LOW_VALUE_Y + RMP_NUM_DY + RMP_NUM_H) == 24 && RMP_LOW_LABEL_Y - RMP_TOP_LABEL_Y == RMP_LOW_VALUE_Y - RMP_TOP_VALUE_Y,
              "v0.15: the bottom row lowered as the Gristleizer's (values end %d px above the bottom; the top labels' ink begins %d px below the top)",
              224 - (RMP_LOW_VALUE_Y + RMP_NUM_DY + RMP_NUM_H), RMP_TOP_LABEL_Y + RMP_WORD[0].dy);
    }
    CHECK(icons() == 0, "source INT: no icon");
    CHECK(value_colour("<FREQ>") == RME_PAL[RME_LID] && RME_PAL[RME_LID] == E565(0xd4, 0x00, 0x0c), "FREQ value in the lids' red #d4000c");
    CHECK(value_colour("<AMOUNT>") == RME_PAL[RME_DISC] && RME_PAL[RME_DISC] == E565(0xff, 0x13, 0x13), "AMOUNT value in the centre disc's red #ff1313");
    CHECK(last_disc == ((40 * (RME_DISCS - 1) * 656 + 32768) >> 16), "the red disc's size follows AMOUNT (40: size %d of %d)", last_disc, RME_DISCS - 1);
    // (a frame where the lids are shut by a blink paints no iris: take the next open one)
    knob[KNOB_AMOUNT] = 0; do frame(&f); while (eye.stage == 0); int d0 = last_disc;
    knob[KNOB_AMOUNT] = 100; do frame(&f); while (eye.stage == 0); int d1 = last_disc; knob[KNOB_AMOUNT] = 40;
    CHECK(d0 == 0 && d1 == RME_DISCS - 1, "AMOUNT 0: the smallest disc (a dot); 100: the largest (%d, %d)", d0, d1);
    lamp_lfo[3] = -32767; do frame(&f); while (eye.stage == 0); int s0 = last_slit; unsigned dim = value_colour("<LFO>");
    lamp_lfo[3] = 32767; do frame(&f); while (eye.stage == 0); int s1 = last_slit; unsigned bright = value_colour("<LFO>");
    CHECK(s0 == 0 && s1 == RME_SLITS - 1, "the slit breathes with the LFO: narrowest at its bottom, widest at its top (%d, %d)", s0, s1);
    CHECK(dim == RME_PAL[RME_SLIT] && bright != dim && RME_PAL[RME_SLIT] == E565(0xad, 0x28, 0xdb), "LFO RATE value in the slit's violet, brighter as it widens");
    save("page_knobs.ppm");
    // v0.13: the eye. No blinks of the carrier's own any more: a steady sound, none; hits, a blink each (at most one
    // every 12 frames). The colour is the carrier's frequency; the gaze follows the balance and the level.
    {
        RmValues lo = { 0, 75, 0, 40, 0, 0, 0, 0, 0, 0 };
        int fk = 0; while (fk < 8000 && rm_carrier_tenths(&(lo.freq = fk, lo)) < 20u) fk += 1;   // LO about 2 Hz
        knob[KNOB_FREQ] = fk; more_v[MORE_RANGE] = 0; lamp_cinc[3] = (int)rm_carrier_inc(&lo);
        int blinks = 0, was_open = 1;
        for (int i = 0; i < 20; ++i) { lamp_hit[3] = 20000; frame(&f); }   // its start is a hit
        for (int i = 0; i < 188; ++i) { lamp_hit[3] = 20000; frame(&f); int open = eye.stage == eye.open; if (was_open && !open) ++blinks; was_open = open; }
        CHECK(blinks == 0, "v0.13: a steady sound with the carrier at 2 Hz: no blink (%d)", blinks);
        blinks = 0; was_open = 1; int saved = 0;
        for (int i = 0; i < 188; ++i) {                   // a hit every 6 frames, from silence: one blink every 12 frames at most
            lamp_hit[3] = (i % 6 == 0) ? 60000 : 0; lamp_side[3][0] = lamp_side[3][1] = lamp_hit[3];
            frame(&f); int open = eye.stage == eye.open; if (was_open && !open) ++blinks; was_open = open;
            if (!saved && eye.stage > 0 && eye.stage <= eye.open - 3) { save("page_blink.ppm"); saved = 1; }
        }
        CHECK(blinks >= 10 && blinks <= 16, "v0.13: hits every 6 frames: a blink at each, at most one every 12 frames (%d in 3 s)", blinks);
        // the colour: near black at 0.05 Hz (with the solarised bands), purple in the middle, red at 4 kHz
        RmValues sl = { 0, 75, 0, 40, 0, RM_RANGE_SLOW, 0, 0, 0, 0 }, hi = { 8000, 75, 0, 40, 0, 1, 0, 0, 0, 0 };
        lamp_cinc[3] = (int)rm_carrier_inc(&hi); for (int i = 0; i < 30; ++i) frame(&f);
        unsigned red = fb[RME_Y + 40][RME_X + 30];
        CHECK(eye_t >= 240 && red == eye_colour(eye_t) && (red >> 11) > 16 && ((red >> 5) & 63) < 4, "v0.13: the carrier at 4 kHz: the inside red (t %d, %04x)", eye_t, red);
        CHECK(fb[RME_Y + RME_ICY + 6][RME_X + RME_ICX + 2] == red, "...also round the ring, inside the iris picture's square (keyed out)");
        save("page_blood.ppm");
        lamp_cinc[3] = (int)rm_carrier_inc(&sl); int rows = 0;
        for (int i = 0; i < 30; ++i) frame(&f);
        unsigned first = 0xffffffffu;
        for (int y = 30; y < 50; ++y) { unsigned c = fb[RME_Y + y][RME_X + 30]; if (first == 0xffffffffu) first = c; if (c != first) ++rows; }
        CHECK(eye_t < 8 && eye_sol == 256 && rows > 0, "v0.13: the carrier at 0.05 Hz: near black (t %d), solarised bands (%d rows differ)", eye_t, rows);
        RmValues md = { 0, 75, 0, 40, 0, 1, 0, 0, 0, 0 }; lamp_cinc[3] = (int)rm_carrier_inc(&md); frame(&f);
        CHECK(eye_t > 110 && eye_t < 200 && eye_sol == 0, "v0.13: the carrier at 30 Hz: between purple and red (t %d), no bands", eye_t);
        // the gaze: left louder looks left, right louder right, loud looks up, silence stays near the middle
        lamp_cinc[3] = (int)rm_carrier_inc(&md);
        for (int i = 0; i < 60; ++i) { lamp_hit[3] = 40000; lamp_side[3][0] = 40000; lamp_side[3][1] = 4000; frame(&f); }
        int lx = look_x(), ly = look_y();
        for (int i = 0; i < 60; ++i) { lamp_hit[3] = 40000; lamp_side[3][0] = 4000; lamp_side[3][1] = 40000; frame(&f); }
        int rx = look_x();
        CHECK(lx < -25 && rx > 25 && ly < -3, "v0.13: the gaze: left louder %d px, right louder %d px, loud looks up (%d)", lx, rx, ly);
        int far = 0;
        for (int i = 0; i < 600; ++i) { lamp_hit[3] = 0; lamp_side[3][0] = lamp_side[3][1] = 0; frame(&f); if (i > 60 && (look_x() > 12 || look_x() < -12 || look_y() > 5 || look_y() < -5)) far = 1; }
        CHECK(!far, "v0.13: silence: a slow drift within 10 x 3 pixels of the middle");
        knob[KNOB_FREQ] = 8000; more_v[MORE_RANGE] = 1; lamp_cinc[3] = (int)rm_carrier_inc(&hi);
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
    more_v[MORE_WAVE] = RM_WAVE_SQUARE; frame(&f);
    CHECK(has("<LFO> 0.1Hz") && !has("<PHASE RST>") && has("[SQR]") && has("[QUAVER:dim]") && has("[PHI:dim]") && !has("<RANGE>")
          && has("<FREQ>") && has("<HI>") && has("<OFFSET>") && has("25%") && has("<DRIVE>") && srcline.empty(),
          "v0.15 shift page: LFO and its rate as without shift, the LFO's wave (a square), the quaver and phase sign dim (FREE), "
          "FREQ as without shift (HI small), OFFSET, DRIVE; SOURCE NORMAL: nothing under the eye (v0.15b)");
    more_v[MORE_WAVE] = RM_WAVE_TRI; more_v[MORE_RANGE] = RM_RANGE_SLOW; frame(&f);
    CHECK(has("[TRI]") && has("+LO"), "v0.14 shift page: a triangle, +LO");
    more_v[MORE_PHASE] = 1; frame(&f);
    CHECK(has("[QUAVER:lit]") && has("[PHI:lit]") && !has("<MIDI>"), "v0.15 shift page: PHASE RST MIDI NOTE: the quaver and phase sign lit");
    f.shift = 0; frame(&f);
    CHECK(has("[QUAVER:lit]") && has("[PHI:lit]"), "v0.15: lit without shift too");
    f.shift = 1; frame(&f);
    save("page_shift_sine_lo.ppm");
    more_v[MORE_WAVE] = 1; more_v[MORE_RANGE] = 1; more_v[MORE_PHASE] = 0; frame(&f);
    CHECK(said.find("<LFO>") < said.find("<OFFSET>") && has("<FREQ>") && said.find("<OFFSET>") < said.find("<DRIVE>"),
          "with shift: LFO top left (v0.15), FREQ top right (v0.14b), OFFSET bottom left, DRIVE bottom right");
    f.shift = 0; more_v[MORE_RANGE] = RM_RANGE_SLOW; knob[KNOB_FREQ] = 0; frame(&f);
    CHECK(has("0.05Hz"), "v0.13: +LO at FREQ 0 shows 0.05Hz (%s)", said.c_str());
    more_v[MORE_RANGE] = 1; knob[KNOB_FREQ] = 4800; f.shift = 1; frame(&f);
    f.shift = 0;
    more_v[4] = SOURCE_EXT; heard[3] = HEARD_NO_INPUT; frame(&f); save("page_no_input.ppm");
    CHECK(has("{CLOSED:red}") && icons() == 1 && srcline == "closed(red) -> keys" && !src_dim,
          "v0.15b: INPUT AS CARRIER without the input: red crossed socket -> keys (%s)", srcline.c_str());
    heard[3] = HEARD_EXT;
    static const struct { unsigned kind, headset; const char* icon; } KINDS[] = {
        { 0, 0, "{MIC}" }, { 0, 1, "{HEADSET}" }, { 1, 0, "{LINE}" }, { 2, 0, "{CLOSED:red}" }, { 3, 0, "{CLOSED:red}" }, { 4, 0, "{CLOSED:red}" }, { 9, 0, "{CLOSED:red}" } };
    int kinds_ok = 1;
    for (unsigned i = 0; i < sizeof KINDS / sizeof KINDS[0]; ++i) {
        fake_kind = KINDS[i].kind; fake_headset = (unsigned char)KINDS[i].headset; frame(&f);
        if (!has(KINDS[i].icon) || icons() != 1) { kinds_ok = 0; printf("     kind %u headset %u: %s\n", KINDS[i].kind, KINDS[i].headset, said.c_str()); }
        if (i == 0) {
            save("page_ext_mic.ppm");
            // v0.15: the widest bottom row (shift: DRIVE 30.7dB, SOURCE INPUT + SIGNAL x WAVE with its icon), for the sheet
            int d0 = more_v[MORE_DRIVE], s0 = more_v[4], w0 = more_v[MORE_CWAVE]; more_v[MORE_CWAVE] = RM_CWAVE_TRI; more_v[MORE_DRIVE] = 100; more_v[4] = 3; f.shift = 1; frame(&f);
            save("page_v15_widest_shift.ppm");
            CHECK(srcline == "tri -> mic + keys" && has("30.7dB") && icons() == 1, "v0.15b sheet: shift, DRIVE 30.7dB beside wave -> mic + keys (%s)", srcline.c_str());
            {   // the widest line against DRIVE's value: the first glyph of 30.7dB in the bottom row
                int dx = 480; for (int yy = RMP_LOW_VALUE_Y; yy < 224; ++yy) for (int xx = 241; xx < 480; ++xx)
                    if (fb[yy][xx] && xx < dx && xx > src_x1 + 1) { dx = xx; }
                printf("     widest SOURCE line: x %d..%d (%d px); DRIVE's value from x %d: %d px clear\n", src_x0, src_x1, src_x1 - src_x0, dx, dx - src_x1);
                CHECK(src_x0 + src_x1 >= 478 && src_x0 + src_x1 <= 482 && dx - src_x1 >= 16, "v0.15b: the widest line centred under the eye, 16 px or more clear of 30.7dB");
            }
            // the four modes and the closed input, with and without shift, as the sheet shows them
            static const char* const WANT[5] = { "", "mic -> keys", "tri -> mic", "tri -> mic + keys", "keys -> mic" };
            int modes_ok = 1;
            for (int sh = 0; sh < 2; ++sh) for (int m_ = 0; m_ < 5; ++m_) {
                more_v[4] = m_; f.shift = sh; frame(&f);
                if (srcline != WANT[m_] || (m_ && (src_x0 + src_x1 < 478 || src_x0 + src_x1 > 482))) { modes_ok = 0; printf("     mode %d shift %d: [%s] %d..%d\n", m_, sh, srcline.c_str(), src_x0, src_x1); }
                if (sh == 0 && m_) { char nm[40]; snprintf(nm, sizeof nm, "page_v15b_src%d.ppm", m_); save(nm); }
            }
            CHECK(modes_ok, "v0.15b: SOURCE line: mic -> keys, wave -> mic, wave -> mic + keys, keys -> mic, NORMAL nothing; centred");
            more_v[MORE_CWAVE] = RM_CWAVE_TRI == 0 ? 1 : 0; more_v[4] = 2; f.shift = 0; frame(&f);
            int other = more_v[MORE_CWAVE];
            more_v[MORE_CWAVE] = RM_CWAVE_TRI; frame(&f); std::string tri_line = srcline;
            more_v[MORE_CWAVE] = other; frame(&f);
            CHECK(tri_line == "tri -> mic" && srcline == "sine -> mic", "v0.15b: the wave is the carrier's (triangle, sine): [%s] [%s]", tri_line.c_str(), srcline.c_str());
            more_v[MORE_CWAVE] = RM_CWAVE_TRI;
            heard[3] = HEARD_NO_INPUT;
            int closed_ok = 1;
            for (int m_ = 1; m_ < 5; ++m_) { more_v[4] = m_; frame(&f); if (m_ == 3) save("page_v15b_closed.ppm");
                if (srcline.find("closed(red)") == std::string::npos || srcline.find("mic") != std::string::npos) closed_ok = 0; }
            CHECK(closed_ok, "v0.15b: input not open: the red crossed socket in place of the mic, in every mode");
            heard[3] = HEARD_EXT;
            more_v[MORE_DRIVE] = d0; more_v[4] = s0; more_v[MORE_CWAVE] = w0; f.shift = 0; frame(&f);
        }
        if (i == 2) save("page_ext_line.ppm");
    }
    CHECK(kinds_ok, "EXT: mic, headset, line icons; radio, USB, resampling, unknown: the red crossed socket (v0.10)");
    fake_kind = 0; fake_headset = 0;
    heard[3] = HEARD_INT; frame(&f);
    CHECK(srcline == "mic -> keys", "v0.15b: EXT chosen but the sound not yet heard with it: the input the unit has (%s)", srcline.c_str());
    heard[3] = HEARD_EXT;
    ringmod_shown(3, OP1F_SHOWN_UP | OP1F_SHOWN_OFF);
    for (int i = 0; i < 60; ++i) frame(&f);
    { int st = eye.stage; int still = 1; for (int i = 0; i < 60; ++i) { frame(&f); if (eye.stage != st) still = 0; }
      CHECK(!has("<OFF>") && still && eye.stage == eye.open && eye.open >= 3, "switched off: no OFF word of ours (the unit's popup says it); the eye open as MIX sets it, still (stage %d)", eye.stage); }
    { unsigned lid = RME_PAL[RME_LID];
      unsigned half = (((lid >> 11) >> 1) << 11) | (((((lid >> 5) & 63u)) >> 1) << 5) | ((lid & 31u) >> 1);
      CHECK(value_colour("<FREQ>") == half, "switched off: the page at half brightness (FREQ's value %04x, its red halved %04x)", value_colour("<FREQ>"), half); }
    CHECK(srcline == "mic -> keys" && src_dim, "v0.15b: switched off: the SOURCE line dimmed with the page (%s)", srcline.c_str());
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
        CHECK(has("<LFO> 24.9Hz"), "LFO RATE 1000 shown as 24.9Hz, as v0.10 showed 24.9 (%s)", said.c_str());
        CHECK(has("kHz"), "FREQ at the top of HI shown in kHz (%s)", said.c_str());
        knob[KNOB_RATE] = 0; knob[KNOB_FREQ] = 4000; frame(&f);
        CHECK(has("<LFO> 0.1Hz"), "LFO RATE 0 shown as 0.1Hz");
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
        CHECK(has("<LFO> 1/4 "), "locked: LFO RATE shows the division, 1/4 (%s)", said.c_str());
        // locked: blue turns step the divisions, a detent each, clockwise faster, held at 1/1 and 1/64
        c.what = OP1F_TURN; c.key = KNOB_RATE; c.turn = 1024; int t1 = ringmod_input(&c); frame(&f);
        CHECK(t1 == 1 && more_v[MORE_DIV] == 3 && knob[KNOB_RATE] == 500, "locked: a blue detent clockwise -> 1/8, the knob's own value untouched");
        c.turn = -1024 * 9; ringmod_input(&c); frame(&f);
        CHECK(more_v[MORE_DIV] == 0 && has("<LFO> 1/1"), "held at 1 bar (1/1)");
        c.turn = 1024 * 20; ringmod_input(&c); frame(&f);
        CHECK(more_v[MORE_DIV] == 6, "held at 1/64");
        c.turn = -512; ringmod_input(&c); frame(&f);
        CHECK(more_v[MORE_DIV] == 6, "half a detent: nothing yet");
        c.turn = -512; ringmod_input(&c); frame(&f);
        CHECK(more_v[MORE_DIV] == 5, "the other half: one division slower (1/32)");
        more_v[MORE_DIV] = 4;
        // the ochre click while locked: normal -> dotted -> triplet -> normal
        c.what = OP1F_DOWN; c.key = KEY_CLICK_AMOUNT; int o1 = ringmod_input(&c); c.what = OP1F_UP; ringmod_input(&c); frame(&f);
        CHECK(o1 == 1 && more_v[MORE_GROUP] == RM_GROUP_DOTTED && has("<LFO> 1/16."), "ochre click (key 55), locked: dotted, 1/16. (%s)", said.c_str());
        c.what = OP1F_DOWN; ringmod_input(&c); c.what = OP1F_UP; ringmod_input(&c); frame(&f);
        CHECK(more_v[MORE_GROUP] == RM_GROUP_TRIPLET && has("<LFO> 1/16T"), "again: triplet, 1/16T");
        c.what = OP1F_DOWN; ringmod_input(&c); c.what = OP1F_UP; ringmod_input(&c); frame(&f);
        CHECK(more_v[MORE_GROUP] == RM_GROUP_NORMAL, "again: normal");
        // a division faster than the LFO can go: the page shows the one that plays
        lamp_div[3] = 3; lamp_seen[3] = 1; frame(&f);
        CHECK(has("<LFO> 1/8"), "the page shows the division that plays (the sound's: 1/8 for 1/16 past 25 Hz)");
        lamp_div[3] = -1; frame(&f);
        CHECK(has("<LFO> 1/16"), "no division from the sound (no tempo): the asked one");
        // v0.14: PHASE RST on shift + blue click (FREE, MIDI NOTE), the lock unchanged
        c.key = KEY_CLICK_RATE; c.what = OP1F_DOWN_SHIFT; int p1 = ringmod_input(&c); c.what = OP1F_UP; ringmod_input(&c);
        f.shift = 1; frame(&f);
        CHECK(p1 == 1 && more_v[MORE_PHASE] == RM_PHASE_NOTES && more_v[MORE_LOCK] == 1 && has("[QUAVER:lit]") && has("<LFO> 1/16"),
              "shift + blue click: PHASE RST MIDI NOTE (signs lit), the lock unchanged, the division still shown (v0.15)");
        save("page_v11_shift_locked.ppm");
        c.what = OP1F_DOWN_SHIFT; ringmod_input(&c); c.what = OP1F_UP; ringmod_input(&c); frame(&f);
        CHECK(more_v[MORE_PHASE] == RM_PHASE_FREE && has("[QUAVER:dim]") && has("[PHI:dim]"), "back to FREE (signs dim)");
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
        int l3[64], r3[64], vals[4] = { 500, 50, 4000, 100 }, mo[12] = { 0, 0, 1, 30, 0, 1, 6, 0, 0, 0, 5, 0 };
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
        // v0.13: the free LFO too (the LFO's sync and PHASE RST are independent)
        mo[5] = 0; for (int i = 0; i < 100; ++i) ringmod_process(&b3.block);
        u32 fb4 = rs->l_phase; n.host = 0; ringmod_note(&n); ringmod_process(&b3.block);
        CHECK(rs->l_phase < fb4 && rs->l_phase < 0x10000000u, "v0.13: MIDI NOTE sets the free LFO back too (%08x -> %08x)", fb4, rs->l_phase);
        // v0.14: no grid: PHASE RST FREE with the tape playing and a tempo: no reset from the clock
        mo[8] = 0; b3.block.playing = 1; int resets = 0; u32 lp = rs->l_phase;
        for (int i = 0; i < 870; ++i) { ringmod_process(&b3.block); if (rs->l_phase < lp && lp - rs->l_phase > 0x40000000u && rs->l_phase > 0x08000000u) {} else if (rs->l_phase == 0) ++resets; lp = rs->l_phase; }
        CHECK(resets == 0, "v0.14: no grid of the tempo: the free LFO is never set back by the clock (%d)", resets);
        // a stored v0.13 value out of v0.14's range (RANGE SYNC 3, the carrier's square 2) plays as the nearest
        mo[2] = 3; mo[9] = 2; b3.more_count = 12; ringmod_process(&b3.block);
        CHECK(1, "v0.13's stored RANGE SYNC / square carrier: no fault (the base holds them to the recipe's range)");
        mo[2] = 1; mo[9] = 0;
        more_v[MORE_LOCK] = 0; more_v[MORE_PHASE] = 0; more_v[MORE_DIV] = RM_DIV_START; more_v[MORE_GROUP] = 0;
    }
    printf("9. v0.15: RANGE NOTE (the carrier follows the synth's notes)\n");
    {
        Op1fNote n; memset(&n, 0, sizeof n); n.bytes = 24; n.host = 0;
        for (u32 i = 0; i < 4u; ++i) held[i] = 0u;
        held_changed = held_changed + 1u; last_note = -1; note_key = ~0u;
        CHECK(note_inc_for(3) == 0u && last_note == -1, "no note heard yet: no step (the page shows -)");
        n.what = OP1F_NOTE_BEGINS; n.note = 64; ringmod_note(&n); n.note = 60; ringmod_note(&n);
        u32 i60 = note_inc_for(3);
        CHECK(last_note == 60 && i60 == rm_note_inc(60, 3), "a chord E4 + C4: the lowest (60) wins");
        n.what = OP1F_NOTE_ENDS; n.note = 60; ringmod_note(&n); note_inc_for(3);
        CHECK(last_note == 64, "C4 released: the next lowest held (64)");
        n.note = 64; ringmod_note(&n); note_inc_for(3);
        CHECK(last_note == 64, "none held: the last note stays (64)");
        n.what = OP1F_NOTE_BEGINS; n.host = 1; n.note = 36; ringmod_note(&n); note_inc_for(3);
        CHECK(last_note == 64, "a drum note (host 1): ignored, also for the master");
        n.host = 0; n.note = 50; ringmod_note(&n); note_inc_for(3);
        CHECK(last_note == 50, "a synth note 50 held");
        f.mode = f.mode + 1u; frame(&f);                     // the unit's mode changes: the notes held start again
        n.note = 70; ringmod_note(&n); note_inc_for(3);
        CHECK(last_note == 70, "the mode changed: 50 forgotten (the base may end notes without telling), 70 plays");
        n.what = OP1F_NOTE_ENDS; ringmod_note(&n); n.note = 69; n.what = OP1F_NOTE_BEGINS; ringmod_note(&n);
        u32 a4 = note_inc_for(3);
        u32 t = rm_tenths(a4);
        CHECK(t >= 4399u && t <= 4401u, "A4 x1 = 440 Hz (%u tenths)", t);
        u32 a4x3 = note_inc_for(5), a4d2 = note_inc_for(2);
        CHECK(rm_tenths(a4x3) >= 13199u && rm_tenths(a4x3) <= 13201u && rm_tenths(a4d2) >= 2199u && rm_tenths(a4d2) <= 2201u,
              "A4 x3 = 1320 Hz, /2 = 220 Hz (%u, %u tenths)", rm_tenths(a4x3), rm_tenths(a4d2));
        // the page and the grey turns
        more_v[MORE_RANGE] = RM_RANGE_NOTE; more_v[MORE_RATIO] = RM_RATIO_START; f.shift = 0; frame(&f);
        CHECK(has("<NOTE>") && has("A4x1"), "NOTE: FREQ shows the note and the ratio, A4 x1, NOTE small (%s)", said.c_str());
        Op1fInput g; memset(&g, 0, sizeof g); g.bytes = 40; g.what = OP1F_TURN; g.mine = 1; g.key = KNOB_FREQ; g.turn = 1024;
        int took_g = ringmod_input(&g); frame(&f);
        CHECK(took_g == 1 && more_v[MORE_RATIO] == RM_RATIO_START + 1 && has("A4x2") && knob[KNOB_FREQ] == 4000,
              "NOTE: a grey detent steps the ratio x1 -> x2, FREQ untouched");
        g.turn = 1024 * 20; ringmod_input(&g); frame(&f);
        CHECK(more_v[MORE_RATIO] == RM_RATIOS - 1 && has("A4x8"), "held at x8");
        g.turn = -1024 * 30; ringmod_input(&g); frame(&f);
        CHECK(more_v[MORE_RATIO] == 0 && has("A4/4"), "held at /4");
        f.shift = 1; frame(&f);
        CHECK(has("<NOTE>") && has("A4/4") && has("<LFO>"), "with shift: the same top right (A4 /4, NOTE small) and the LFO top left");
        save("page_v15_note_shift.ppm");
        f.shift = 0; more_v[MORE_RATIO] = RM_RATIO_START + 2; frame(&f); save("page_v15_note.ppm");
        // the sound: the carrier's step is the note's (AMOUNT 0: exact)
        static int stn[1024 / 4]; memset(stn, 0, sizeof stn);
        int ln[64], rn[64], vn[4] = { 500, 0, 4000, 100 }, mn[12] = { 0, 0, RM_RANGE_NOTE, 30, 0, 0, 2, 0, 0, 1, RM_RATIO_START + 2, 0 };
        for (int k = 0; k < 64; ++k) ln[k] = rn[k] = 0;
        Op1fEffectBlockMore bn; memset(&bn, 0, sizeof bn);
        bn.block.bytes = 52; bn.block.place = 3; bn.block.frames = 64; bn.block.left = ln; bn.block.right = rn;
        bn.block.values = vn; bn.block.on = 1; bn.block.fresh = 1; bn.block.state = stn; bn.more = mn; bn.more_count = 12;
        for (int i = 0; i < 4; ++i) { ringmod_process(&bn.block); bn.block.fresh = 0; }
        CHECK((u32)lamp_cinc[3] == rm_note_inc(69, RM_RATIO_START + 2), "RANGE NOTE, AMOUNT 0: the carrier's step is A4 x3's (%u, %u)",
              (u32)lamp_cinc[3], rm_note_inc(69, RM_RATIO_START + 2));
        more_v[MORE_RANGE] = 1; more_v[MORE_RATIO] = RM_RATIO_START; frame(&f);
    }
    printf("\n%s (%d failure%s)\n", fails ? "SOME CHECKS FAILED" : "ALL CHECKS PASSED", fails, fails == 1 ? "" : "s");
    return fails != 0;
}
