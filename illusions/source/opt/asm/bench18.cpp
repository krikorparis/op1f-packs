// bench18.cpp (v0.18): CYCLES of illusions_render; the bench's sound (layer 2 +3 dB) then both layers at 0 dB. From bench17.cpp (v0.17 proposal): CYCLES of illusions_render (asm render + OUTPUT + AUTO PAN), from bench_page.cpp's stubs.
// bench_page.cpp (v0.14): the simulator's CYCLES for illusions' frame function with its page up, the base's own paint
// code linked (build_r6b_paint.cpp). Layers made here (no drop); notes faked through render's two words (v0.14).
// Prints: whole frame; idle held frames (average, most); sounding held frames (average, most). V13: v0.13's every frame.
#include "illusions.cpp"
extern "C" unsigned cycles_now(void);
extern "C" void out_int(unsigned);
static unsigned short canv[2][480 * 256];
static unsigned short* cur;
static int params_[8] = {64, 20, 7, 50, 34, 0, 0, 0}, mores_[34];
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
int op1f_param_heard(const Op1fCard*, unsigned, unsigned, unsigned i, int* o) { *o = params_[i & 7]; return 0; }
int op1f_more_get(const Op1fCard*, unsigned, unsigned, unsigned i, int* o) { if (i > 33) return -5; *o = mores_[i]; return 0; }
int op1f_more_set(const Op1fCard*, unsigned, unsigned, unsigned i, int v) { if (i < 34) mores_[i] = v; return 0; }
int op1f_sample_get(const Op1fCard*, unsigned, Op1fSample*) { return -6; }
int op1f_sample_drop(const Op1fCard*, unsigned, unsigned) { return -6; }
int op1f_write(const Op1fCard*, unsigned, const char*, const void*, unsigned n) { return (int)n; }
int op1f_read_part(const Op1fCard*, unsigned, const char*, unsigned, void*, unsigned) { return -1; }
}

static IlVoice vs; static int outb[256]; static int mv[34];
static void run(unsigned count, int db, int pan, int churn, int amt = 0, int ty = 0) {
    for (unsigned i = 0; i < sizeof vs / 4; ++i) ((int*)&vs)[i] = 0;
    Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.rate = 88200; b.block.out = outb;
    b.block.values = params_; b.block.step = 21426141u; b.block.state = &vs; b.more = mv; b.more_count = count;
    mv[M_OUT] = db; if (count > 31u) mv[M_PAN] = pan; mv[M_MOD] = amt; mv[M_MODT] = ty;
    unsigned total = 0, peak = 0;
    for (int blk = 0; blk < 40; ++blk) {
        b.block.events = blk == 0 ? (OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS) : 0;
        if (churn && count > 31u) mv[M_PAN] = 50 + (blk & 1);            // the knob turned every block: gains worked out again
        const unsigned t0 = cycles_now(); illusions_render(&b.block); const unsigned t1 = cycles_now();
        if (blk >= 8) { total += t1 - t0; if (t1 - t0 > peak) peak = t1 - t0; }
    }
    out_int(total / 32u); out_int(peak);
}
int main() {
    const int ms0[28] = {1, 22, 0, 40, 255, 1, 0, 4095, 255, 0, 1, 30, 0, 60, 255, 0, 0, 4095, 255, 0, 0, 49, 0, 0, 52, 200, 0, 0};
    for (int i = 0; i < 28; ++i) mv[i] = ms0[i];
    params_[1] = 40;                                     // RESO 40
    pool = pool_mem;
    unsigned seed = 1;
    for (unsigned l = 0; l < 2; ++l) {
        unsigned char* d = pool_mem + l * REGION + HEAD; const unsigned n = l ? 40000u : 30000u;
        for (unsigned i = 0; i < n; ++i) { seed = seed * 1103515245u + 12345u; d[i] = (unsigned char)(((seed >> 16) & 254u) + 1u); }
        lay_st[l] = l ? 40 : 34; lay_stereo[l] = 0; lay_frames[l] = n;
    }
    for (int boost = 1; boost >= 0; --boost) {           // the bench's sound (layer 2 +3 dB), then both layers at 0 dB
    mv[24] = boost ? 52 : 49;
    run(34, 0, 0, 0);            // v0.18, the modulation off
    run(34, 0, 0, 0, 100, 0);    // ring
    run(34, 0, 0, 0, 100, 1);    // fm
    run(34, 0, 0, 0, 100, 2);    // am
    run(34, 0, 0, 0, 100, 3);    // sync
    run(34, 0, 100, 0, 100, 1);  // fm + AUTO PAN 100
    }
    return 0;
}
