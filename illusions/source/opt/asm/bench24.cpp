// bench24.cpp (v0.24): CYCLES of illusions_render with the vel pages (from bench21.cpp's stubs). Built twice, against v0.23
// and v0.24 (-DV24: the return times set); each case 40 blocks, the average of blocks 8..39 and the peak.
//   A pages off, key held; B the three vel pages on, key held; C B with the key let go at block 4 and return 127 (gliding
//   all through the blocks measured); D B let go at block 4, return 1 (over by block 11); E C with keymap on and fm.
#include "illusions.cpp"
extern "C" unsigned cycles_now(void);
extern "C" void out_int(unsigned);
static unsigned short canv[2][480 * 256];
static unsigned short* cur;
static int params_[8] = {64, 20, 7, 50, 34, 0, 0, 0}, mores_[64];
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
int op1f_more_get(const Op1fCard*, unsigned, unsigned, unsigned i, int* o) { if (i > 63) return -5; *o = mores_[i]; return 0; }
int op1f_more_set(const Op1fCard*, unsigned, unsigned, unsigned i, int v) { if (i < 64) mores_[i] = v; return 0; }
int op1f_sample_get(const Op1fCard*, unsigned, Op1fSample*) { return -6; }
int op1f_sample_drop(const Op1fCard*, unsigned, unsigned) { return -6; }
int op1f_write(const Op1fCard*, unsigned, const char*, const void*, unsigned n) { return (int)n; }
int op1f_read_part(const Op1fCard*, unsigned, const char*, unsigned, void*, unsigned) { return -1; }
void op1f_paint_block(void*, int, int, int, int, const unsigned short*, int, int) {}
void op1f_paint_box(void*, int, int, int, int, unsigned) {}
int op1f_paint_text(void*, int, int, const char*, unsigned, int) { return 0; }
}


static IlVoice vs; static int outb[256]; static int mv[64];
static void run(int vel_on, int keys, int amt, int ret, int up) {
    for (unsigned i = 0; i < sizeof vs / 4; ++i) ((int*)&vs)[i] = 0;
    Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.rate = 88200; b.block.out = outb;
    b.block.values = params_; b.block.step = 21426141u; b.block.state = &vs; b.more = mv; b.more_count = MORES; b.block.velocity = 90 << 24;
    mv[M_MOD] = amt; mv[M_MODT] = 1;
    mv[M_KEYS] = keys; mv[M_SPLIT] = 69; mv[M_XFADE] = 24; mv[M_XOFF] = 0; mv[M_OCT1] = 0; mv[M_OCT2] = 0; mv[M_KMOD] = 0;
    for (unsigned pg = 1; pg <= 3; ++pg) {
        mv[vm(pg, VF_ON)] = vel_on; mv[vm(pg, VF_SPLIT)] = 64; mv[vm(pg, VF_XFADE)] = 64; mv[vm(pg, VF_GREY)] = pg == 1 ? 0 : 40;
#ifdef V24
        mv[vm(pg, VF_RET)] = ret;
#else
        mv[vm(pg, VF_RET)] = 0; (void)ret;
#endif
    }
    unsigned total = 0, peak = 0;
    for (int blk = 0; blk < 40; ++blk) {
        b.block.events = blk == 0 ? (OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS) : (up && blk == 4) ? OP1F_VOICE_ENDS : 0;
        const unsigned t0 = cycles_now(); illusions_render(&b.block); const unsigned t1 = cycles_now();
        if (blk >= 8) { total += t1 - t0; if (t1 - t0 > peak) peak = t1 - t0; }
    }
    out_int(total / 32u); out_int(peak);
}
int main() {
    const int ms0[28] = {1, 22, 0, 40, 255, 1, 0, 4095, 255, 0, 1, 30, 0, 60, 255, 0, 0, 4095, 255, 0, 0, 49, 0, 0, 49, 0, 0, 0};
    for (int i = 0; i < 64; ++i) mv[i] = 0;
    for (int i = 0; i < (int)MORES; ++i) mv[i] = IL_MORE_START[i];
    for (int i = 0; i < 28; ++i) mv[i] = ms0[i];
    params_[1] = 40;
    pool = pool_mem;
    unsigned seed = 1;
    for (unsigned l = 0; l < 2; ++l) {
        unsigned char* d = pool_mem + l * REGION + HEAD; const unsigned n = l ? 40000u : 30000u;
        for (unsigned i = 0; i < n; ++i) { seed = seed * 1103515245u + 12345u; d[i] = (unsigned char)(((seed >> 16) & 254u) + 1u); }
        lay_st[l] = l ? 40 : 34; lay_stereo[l] = 0; lay_frames[l] = n;
    }
    run(0, 0, 0, 0, 0);      // A
    run(1, 0, 0, 0, 0);      // B
    run(1, 0, 0, 127, 1);    // C
    run(1, 0, 0, 1, 1);      // D
    run(1, 1, 100, 127, 1);  // E
    run(0, 0, 0, 127, 1);    // F: pages off, let go, return set (nothing to return)
    return 0;
}
