// bench25.cpp (v0.25): simulator CYCLES of illusions_render, fwdbwd with the turn crossfade. Built against v0.24 and v0.25
// (asm). Each case 64 blocks: the average of blocks 8..63 and the peak. One layer of 30,000 frames (both oscillators on it,
// MIX 50), RESO 40, A4 (1.68 frames a DOC frame).
//   A fwd loop (control: il_line_m)       B bwd loop, fade 20 % (il_line_x)
//   C fwdbwd loop 1000 frames, fade 0     D same, fade 10 %      E same, fade 100 % (every frame in a turn zone)
//   F E with VOLUME +12 dB (il_line_b)    G E with fm 50 (il_line_mod)
//   H fwdbwd loop 200 frames, fade 100 % (a turn every ~2 blocks)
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
static void setpos(int layer, int field, unsigned fr) { mv[mi(layer, field)] = (int)(fr >> 8); mv[mi(layer, field) + 1] = (int)(fr & 255u); }
static void run(int mode, unsigned ls, unsigned le, int fade, int vol, int mod) {
    for (int i = 0; i < 64; ++i) mv[i] = 0;
    for (int i = 0; i < (int)MORES; ++i) mv[i] = IL_MORE_START[i];
    setpos(0, F_START, ls > 200 ? ls - 200 : 0); setpos(0, F_END, 29999); mv[mi(0, F_LOOP)] = 1; setpos(0, F_LSTART, ls); setpos(0, F_LEND, le);   // the note starts 200 frames before the loop
    mv[vi(0, V_MODE)] = mode; mv[vi(0, V_VOL)] = vol; mv[vi(1, V_VOL)] = vol; mv[M_FADE] = fade; mv[M_MOD] = mod; mv[M_MODT] = 1;
    for (unsigned i = 0; i < sizeof vs / 4; ++i) ((int*)&vs)[i] = 0;
    Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.rate = 88200; b.block.out = outb;
    b.block.values = params_; b.block.step = 21426141u; b.block.state = &vs; b.more = mv; b.more_count = MORES; b.block.velocity = 90 << 24;
    unsigned total = 0, peak = 0;
    for (int blk = 0; blk < 64; ++blk) {
        b.block.events = blk == 0 ? (OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS) : 0;
        const unsigned t0 = cycles_now(); illusions_render(&b.block); const unsigned t1 = cycles_now();
        if (blk >= 8) { total += t1 - t0; if (t1 - t0 > peak) peak = t1 - t0; }
    }
    out_int(total / 56u); out_int(peak);
}
int main() {
    params_[0] = 64; params_[1] = 40; params_[2] = 7; params_[3] = 50;
    pool = pool_mem;
    unsigned seed = 1;
    unsigned char* d = pool_mem + HEAD;
    for (unsigned i = 0; i < 30000u; ++i) { seed = seed * 1103515245u + 12345u; d[i] = (unsigned char)(((seed >> 16) & 254u) + 1u); }
    lay_st[0] = 34; lay_stereo[0] = 0; lay_frames[0] = 30000u; lay_frames[1] = 0; lay_nq[0] = 256;
    run(0, 10000, 10999, 0, 49, 0);     // A
    run(1, 10000, 10999, 20, 49, 0);    // B
    run(2, 10000, 10999, 0, 49, 0);     // C
    run(2, 10000, 10999, 10, 49, 0);    // D
    run(2, 10000, 10999, 100, 49, 0);   // E
    run(2, 10000, 10999, 100, 61, 0);   // F (+12 dB)
    run(2, 10000, 10999, 100, 49, 50);  // G
    run(2, 10000, 10199, 100, 49, 0);   // H
    return 0;
}
