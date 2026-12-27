// test_empty48.cpp (2026-12-26): the EMPTY sampler in the Blackfin simulator: the page drawn whole once the title is complete, then SAMPLING,
// knobs, clicks. A step: number, view, pg_quiet (must be 0), a check word of the page under the panes (must change). -DHOW=2 shows the bug. run_empty48.sh
// bench47.cpp: opt/bench33/bench33.cpp + the three file calls v0.40 added + a V47 block (the centre's glow). Rows before V47 unchanged.
// bench32.cpp: v030/src/bench30.cpp + a V32 block (OUTPUT). Everything before it unchanged: rows comparable with v0.30's.
// bench30.cpp (v0.30: bench29 + a V30 block: VEL L D M, its bar, the dots); bench_page.cpp (v0.14): the simulator's CYCLES for illusions' frame function with its page up, the base's own paint
// code linked (build_r6b_paint.cpp). Layers made here (no drop); notes faked through render's two words (v0.14).
// Prints: whole frame; idle held frames (average, most); sounding held frames (average, most). V13: v0.13's every frame.
#include "illusions.cpp"
extern "C" unsigned cycles_now(void);
extern "C" void out_int(unsigned);
static unsigned short canv[2][480 * 256];
static unsigned short* cur;
static int params_[8] = {64, 20, 7, 50, 34, 0, 0, 0}, mores_[56];
static unsigned char pool_mem[2 * REGION + 64];
extern "C" {
const Op1fCard op1f_card_illusions = {};
const unsigned op1f_sample_1 = 1, op1f_more_1 = 1, op1f_read_part_1 = 1, op1f_hold_1 = 1;
unsigned op1f_cards_calling() asm("op1f_cards_calling");
unsigned op1f_cards_calling() { return 1; }
void* op1f_cards_canvas() asm("op1f_cards_canvas");
void* op1f_cards_canvas() { return cur; }
void op1f_log(int, const char*, int, const char*, ...) {}
void* op1f_memory(const Op1fCard*, unsigned ask) { return ask == 1 ? (void*)pool_mem : 0; }
int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
unsigned op1f_riding(const Op1fCard*, unsigned) { return 0; }
int op1f_param_get(const Op1fCard*, unsigned, unsigned, unsigned i, int* o) { *o = params_[i & 7]; return 0; }
int op1f_param_set(const Op1fCard*, unsigned, unsigned, unsigned i, int v) { params_[i & 7] = v; return 0; }
int op1f_param_heard(const Op1fCard*, unsigned, unsigned, unsigned i, int* o) { *o = params_[i & 7]; return 0; }
int op1f_more_get(const Op1fCard*, unsigned, unsigned, unsigned i, int* o) { if (i > 55) return -5; *o = mores_[i]; return 0; }
int op1f_more_set(const Op1fCard*, unsigned, unsigned, unsigned i, int v) { if (i < 56) mores_[i] = v; return 0; }
int op1f_sample_get(const Op1fCard*, unsigned, Op1fSample*) { return -6; }
int op1f_sample_drop(const Op1fCard*, unsigned, unsigned) { return -6; }
int op1f_write(const Op1fCard*, unsigned, const char*, const void*, unsigned n) { return (int)n; }
int op1f_read(const Op1fCard*, unsigned, const char*, void*, unsigned) { return OP1F_NO_FILE; }
int op1f_list(const Op1fCard*, unsigned, char*, unsigned) { return 0; }
int op1f_remove(const Op1fCard*, unsigned, const char*) { return OP1F_NO_FILE; }
int op1f_read_part(const Op1fCard*, unsigned, const char*, unsigned, void*, unsigned) { return -1; }
}
static unsigned fno, msn;
static unsigned frame(unsigned held) {
    const unsigned p = fno & 1u; cur = canv[p];
    if (!held) for (int i = 0; i < 480 * 256; ++i) cur[i] = 0;
    Op1fFrameHeld f = {}; f.frame.bytes = 48; f.frame.page = &op1f_card_illusions; f.frame.canvas = cur;
    f.frame.frame = fno; f.frame.ms = msn; f.held = held; f.picture = p;
    const unsigned t0 = cycles_now();
    illusions_frame(&f.frame);
    const unsigned t1 = cycles_now();
    ++fno; msn += 17;
    return t1 - t0;
}
int main() {
    const int ms0[28] = {1, 22, 0, 40, 255, 1, 0, 4095, 255, 0, 1, 30, 0, 60, 255, 0, 0, 4095, 255, 0, 0, 49, 0, 0, 52, 200, 0, 0};
    for (int i = 0; i < 28; ++i) mores_[i] = ms0[i];
    mores_[28] = 30;
    illusions_shown(0, OP1F_SHOWN_UP);
    frame(0);                                            // pool taken
    for (int i = 0; i < 4; ++i) frame(0); for (int i = 0; i < 130; ++i) frame(1);
    auto in = [&](unsigned what, unsigned k, unsigned sh, int t) { Op1fInput e = {}; e.bytes = 40; e.what = what; e.key = k; e.mine = 1; e.shift = sh; e.turn = t; e.thread = OP1F_KEY_THREAD; illusions_input(&e); };
    auto clk = [&](unsigned k, unsigned sh) { in(sh ? OP1F_DOWN_SHIFT : OP1F_DOWN, k, sh, 0); in(OP1F_UP, k, sh, 0); };
    auto say = [&](unsigned t) { for (int i = 0; i < 6; ++i) frame(1); out_int(t); out_int(loop_view); out_int(pg_quiet); const unsigned p = (fno - 1u) & 1u; unsigned h = 2166136261u; for (int x = 0; x < 480; ++x) for (int y = 128; y < 224; ++y) { if (y >= 141 && y < 212 && x > 150 && x < 330) continue; h = (h ^ canv[p][x * 256 + y]) * 16777619u; } out_int(h >> 4); };
    say(1);
#if HOW == 1
    clk(CLICK_RED, 0); say(11);                            // the other drop layer
#elif HOW == 2
    frame(0); frame(0); say(12);                           // the page drawn whole (as the display asks at times)
#elif HOW == 3
    clk(CLICK_BLUE, 1); say(2); clk(CLICK_GREY, 0); say(13); clk(CLICK_GREY, 0); say(14); clk(CLICK_GREY, 0); say(15); clk(CLICK_BLUE, 1); clk(CLICK_RED, 0); say(16);
#endif
    clk(CLICK_BLUE, 1); say(2); for (int k = 0; k < 4; ++k) in(OP1F_TURN, k, 0, 3 * 1024); say(3); for (int k = 0; k < 4; ++k) in(OP1F_TURN, k, 0, -5 * 1024); say(4); clk(CLICK_GREY, 0); say(5); clk(CLICK_BLUE, 1); say(6); clk(CLICK_OCHRE, 1); say(7);
    return 0;
}
