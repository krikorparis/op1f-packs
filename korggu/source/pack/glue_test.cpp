// glue_test.cpp: runs korggu.cpp's card functions on a computer with stand-ins for the base's helpers (as The Ring's
// glue_test). Not a proof that the pack works on the unit (only the unit's log can say that); it checks the pack's
// own logic: the ring filled only for the place whose page is up, MUTE and THRU and their fade, the note heard
// through the whole chain (process -> ring -> frame -> ear -> page), the INPUT source (mic / line taken, radio not),
// REF's own steps (slow, fast, shift + click back to 440.0), the clicks and shift + ochre becoming more values, and
// the page painted. Writes glue_*.ppm.
//   g++ -std=gnu++11 -DOP1F_HOST -I<open-field>/module -include glue_prelude.h glue_test.cpp -o glue_test && ./glue_test
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <stdlib.h>

static volatile unsigned fake_kind = 0;
static int fake_block[128];
#define KG_INPUT_BLOCK ((const int*)fake_block)
#define KG_INPUT_KIND fake_kind
#include "korggu.cpp"

static int knob[4] = { 4400, 0, 40, 50 };
static int more_v[3] = { 0, 0, 0 };   // v0.2: THRU by default
static int fails, checks;
static unsigned short fb[224][480];
static long painted;

static void check(int ok, const char* what) { ++checks; if (!ok) { ++fails; printf("  FAIL: %s\n", what); } else printf("  ok: %s\n", what); }

extern "C" void op1f_log(int, const char*, int, const char* format, ...) {
    va_list a; va_start(a, format); printf("     log: "); vprintf(format, a); printf("\n"); va_end(a);
}
extern "C" void op1f_paint_box(void*, int x, int y, int w, int h, unsigned c) {
    for (int j = y; j < y + h; ++j) for (int i = x; i < x + w; ++i) if (i >= 0 && i < 480 && j >= 0 && j < 224) { fb[j][i] = (unsigned short)c; ++painted; }
}
extern "C" void op1f_paint_line(void*, int x0, int y0, int x1, int y1, int width, unsigned c) {
    int back = (width - 1) >> 1, dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) { op1f_paint_box(0, x0 - back, y0 - back, width, width, c); if (x0 == x1 && y0 == y1) break; int e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; } }
}
extern "C" int op1f_param_heard(const Op1fCard*, unsigned, unsigned, unsigned i, int* out) { *out = knob[i]; return 0; }
extern "C" int op1f_param_get(const Op1fCard*, unsigned, unsigned, unsigned i, int* out) { *out = knob[i]; return 0; }
extern "C" int op1f_param_set(const Op1fCard*, unsigned, unsigned, unsigned i, int v) { knob[i] = v; return 0; }
extern "C" int op1f_more_get(const Op1fCard*, unsigned, unsigned, unsigned i, int* out) { *out = more_v[i]; return 0; }
extern "C" int op1f_more_set(const Op1fCard*, unsigned, unsigned, unsigned i, int v) { more_v[i] = v; return 0; }

static Op1fEffect table;
static Op1fAsk asks[1];
extern "C" const Op1fCard op1f_card_korggu = { 0x44524143, 64, 10, 1, "korggu", korggu_frame, 0, 0, korggu_input, 0, 0, asks, 1 };

static unsigned char state[16] __attribute__((aligned(4)));
static int L[64], R[64];
static double ph_sound, ph_input;
static unsigned blocks;

// one block of a saw at `hz` through the effect at `place`; the input block gets a sine at `in_hz`
static void block(unsigned place, double hz, double in_hz, int fresh) {
    for (int i = 0; i < 64; ++i) {
        double v = 0.5 * (2 * (ph_sound - floor(ph_sound)) - 1);
        L[i] = R[i] = (int)(v * 2147483647.0);
        ph_sound += hz / 44100.0;
        int w = (int)(0.3 * sin(2 * M_PI * ph_input) * 2147483647.0);
        fake_block[2 * i] = fake_block[2 * i + 1] = w;
        ph_input += in_hz / 44100.0;
    }
    Op1fEffectBlockMore b;
    memset(&b, 0, sizeof b);
    b.block.bytes = sizeof b; b.block.place = place; b.block.frames = 64; b.block.left = L; b.block.right = R;
    b.block.values = knob; b.block.fresh = (unsigned)fresh; b.block.state = state; b.block.on = 1;
    b.more = more_v; b.more_count = 3;
    korggu_process(&b.block);
    ++blocks;
}

static void frame(unsigned ms) {
    Op1fFrame f; memset(&f, 0, sizeof f);
    f.bytes = 40; f.page = &op1f_card_korggu; f.canvas = (void*)fb; f.ms = ms;
    memset(fb, 0, sizeof fb); painted = 0;
    korggu_frame(&f);
}

static unsigned now_ms;
// n frames, each after 12 blocks (690 blocks a second, 60 frames)
static void run(int n, unsigned place, double hz, double in_hz) {
    for (int f = 0; f < n; ++f) { for (int b = 0; b < 12; ++b) block(place, hz, in_hz, 0); now_ms += 17; frame(now_ms); }
}

static void key(unsigned what, unsigned k, int turn, unsigned shift, int* took) {
    Op1fInput e; memset(&e, 0, sizeof e);
    e.bytes = 40; e.what = what; e.key = k; e.turn = turn; e.shift = shift; e.mine = 1;
    *took = korggu_input(&e);
}

static void save(const char* name) {
    FILE* f = fopen(name, "wb"); fprintf(f, "P6 480 224 255\n");
    for (int y = 0; y < 224; ++y) for (int x = 0; x < 480; ++x) { unsigned c = fb[y][x]; unsigned char p[3] = { (unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3) }; fwrite(p, 1, 3, f); }
    fclose(f);
}

int main() {
    table.head.bytes = 196; strcpy(table.head.name, "korggu"); table.head.shown = korggu_shown; table.count = 4;
    const char* names[4] = { "ref", "transpose", "gate", "speed" };
    const int lo[4] = { 4300, -12, 0, 0 }, hi[4] = { 4500, 12, 100, 100 }, st[4] = { 4400, 0, 40, 50 };
    for (int i = 0; i < 4; ++i) { strcpy(table.params[i].name, names[i]); table.params[i].low = lo[i]; table.params[i].high = hi[i]; table.params[i].start = st[i]; }
    asks[0].kind = 7; asks[0].bytes = 196; asks[0].what = &table;

    printf("1. no page: THRU by default (v0.2), nothing is taken\n");
    frame(0);
    block(3, 220, 0, 1);
    int sounding = 1; for (int i = 0; i < 64; ++i) sounding &= L[i] != 0;
    check(sounding, "THRU from the first block (fresh): the sound goes through");
    check(ring_at == 0, "the ring is not filled while no page is up");

    printf("2. the page up at synth 3: an A3 saw (220 Hz) heard\n");
    korggu_shown(3, OP1F_SHOWN_UP);
    run(40, 3, 220.0, 0);
    check(ring_at > 0, "the ring fills for the place whose page is up");
    check(view.note == 57, "the note heard is A3 (57)");
    printf("     deviation %d hundredths of a cent, %u tenths of a hertz\n", view.dev, view.hz10);
    check(view.dev > -30 && view.dev < 30, "within 0.3 cent");
    check(view.hz10 >= 2199 && view.hz10 <= 2201, "220.0 Hz shown");
    check(painted > 10000, "the page is painted");
    save("glue_a3.ppm");
    unsigned before = ring_at;
    block(5, 220, 0, 0);
    check(ring_at == before, "another place's block is not taken");

    printf("3. 3 cents sharp, then a semitone: the reading follows\n");
    run(40, 3, 220.0 * pow(2, 3.0 / 1200), 0);
    printf("     deviation %d\n", view.dev);
    check(view.note == 57 && view.dev > 270 && view.dev < 330, "A3 +3 cents");
    run(30, 3, 233.08, 0);
    check(view.note == 58, "A#3 after a semitone up");

    printf("4. red click: MUTE, faded over one block, then silent; a second click: THRU, untouched\n");
    int took = 0;
    key(OP1F_DOWN, KEY_CLICK_RED, 0, 0, &took); check(took, "red click taken");
    key(OP1F_UP, KEY_CLICK_RED, 0, 0, &took); check(took, "its up taken");
    run(1, 3, 220, 0);
    check(more_v[MORE_MUTE] == 1, "THRU -> MUTE");
    block(3, 220, 0, 0);                                  // the fade's block
    int faded = L[63] == 0 || (L[63] > -2000000 && L[63] < 2000000);
    check(faded && L[0] != 0, "the switch's block fades out");
    block(3, 220, 0, 0);
    int silent = 1; for (int i = 0; i < 64; ++i) silent &= L[i] == 0 && R[i] == 0;
    check(silent, "MUTE: silent after the fade");
    key(OP1F_DOWN, KEY_CLICK_RED, 0, 0, &took); key(OP1F_UP, KEY_CLICK_RED, 0, 0, &took);
    run(1, 3, 220, 0);
    check(more_v[MORE_MUTE] == 0, "MUTE -> THRU");
    block(3, 220, 0, 0);
    double ph = ph_sound; int l0[64]; for (int i = 0; i < 64; ++i) { double v = 0.5 * (2 * (ph - floor(ph)) - 1); l0[i] = (int)(v * 2147483647.0); ph += 220 / 44100.0; }
    block(3, 220, 0, 0);
    int same = 1; for (int i = 0; i < 64; ++i) same &= L[i] == l0[i];
    check(same, "THRU: the sound goes through untouched");

    printf("5. grey click: INPUT; line in with an E2 (82.41 Hz); then the radio: NO INPUT\n");
    key(OP1F_DOWN, KEY_CLICK_GREY, 0, 0, &took); key(OP1F_UP, KEY_CLICK_GREY, 0, 0, &took);
    fake_kind = 1;
    run(60, 3, 220, 82.41);
    check(more_v[MORE_SOURCE] == 1, "source -> INPUT");
    check(view.note == 40, "E2 heard from line in (40)");
    printf("     deviation %d\n", view.dev);
    save("glue_line_e2.ppm");
    fake_kind = 2;
    before = ring_at;
    run(5, 3, 220, 82.41);
    check(ring_at == before, "the radio is not taken");
    check(heard_kind[3] == KG_HEARD_NO_INPUT, "NO INPUT");
    run(80, 3, 220, 82.41);
    save("glue_no_input.ppm");
    check(view.note < 0, "the note goes after the hold");
    fake_kind = 0;
    key(OP1F_DOWN, KEY_CLICK_GREY, 0, 0, &took); key(OP1F_UP, KEY_CLICK_GREY, 0, 0, &took);
    run(2, 3, 220, 0);

    printf("6. REF: a slow detent 0.1 Hz, a fast turn 1 Hz a detent, shift + blue click 440.0\n");
    key(OP1F_TURN, KNOB_REF, STEP, 0, &took); check(took, "blue turn taken"); run(1, 3, 220, 0); now_ms += 300;
    check(knob[KNOB_REF] == 4401, "440.1");
    for (int i = 0; i < 4; ++i) { key(OP1F_TURN, KNOB_REF, STEP, 0, &took); now_ms += 0; frame(now_ms += 20); }
    printf("     REF %d\n", knob[KNOB_REF]);
    check(knob[KNOB_REF] > 4410, "fast turns: whole hertz");
    key(OP1F_DOWN_SHIFT, KEY_CLICK_BLUE, 0, 1, &took); check(took, "shift + blue click taken"); key(OP1F_UP, KEY_CLICK_BLUE, 0, 1, &took);
    run(1, 3, 220, 0);
    check(knob[KNOB_REF] == 4400, "back to 440.0");
    key(OP1F_DOWN, KEY_CLICK_BLUE, 0, 0, &took); check(!took, "a plain blue click stays the unit's");
    key(OP1F_TURN, KNOB_GATE, STEP, 0, &took); check(!took, "grey turns stay the unit's");

    printf("7. shift + ochre: DO RE MI\n");
    key(OP1F_TURN, KNOB_TRANSPOSE, STEP, 1, &took); check(took, "shift + ochre taken");
    run(30, 3, 392.0, 0);
    check(more_v[MORE_NOTATION] == 1, "notation -> DO RE MI");
    save("glue_sol.ppm");

    printf("8. switched off, and the page gone\n");
    korggu_shown(3, OP1F_SHOWN_UP | OP1F_SHOWN_OFF);
    frame(now_ms += 17);
    save("glue_off.ppm");
    korggu_shown(3, 0);
    frame(now_ms += 17);
    check(listened == NOWHERE, "nothing listened to without the page");
    printf("\n%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
