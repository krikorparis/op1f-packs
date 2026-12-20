// vel_bitexact24.cpp (v0.24): the card's render with the vel pages, held notes (and key-up with return 0) against v0.23:
// build twice (-I v0.23 / -I v0.24, -DV24 for v0.24), each writes its output; the two files must be equal.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "illusions.cpp"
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


static IlVoice vs[6]; static int outb[256], mv[64];
static unsigned rs = 777; static unsigned rnd() { rs = rs * 1664525u + 1013904223u; return rs >> 8; }
int main(int argc, char** argv) {
    FILE* f = fopen(argv[1], "wb"); const int cases = argc > 2 ? atoi(argv[2]) : 2000;
    pool = pool_mem; unsigned seed = 1;
    for (unsigned l = 0; l < 2; ++l) {
        unsigned char* d = pool_mem + l * REGION + HEAD; const unsigned n = l ? 40000u : 30000u;
        for (unsigned i = 0; i < n; ++i) { seed = seed * 1103515245u + 12345u; d[i] = (unsigned char)(((seed >> 16) & 254u) + 1u); }
        lay_st[l] = l ? 40 : 34; lay_stereo[l] = 0; lay_frames[l] = n;
    }
    long blocks = 0, after = 0;
    for (int c = 0; c < cases; ++c) {
        for (int i = 0; i < 64; ++i) mv[i] = 0;
        for (unsigned i = 0; i < (unsigned)MORES; ++i) mv[i] = IL_MORE_START[i];
        params_[0] = rnd() % 100; params_[1] = rnd() % 41; params_[2] = rnd() % 100; params_[3] = rnd() % 101;
        mv[M_MOD] = (rnd() & 1) ? rnd() % 101 : 0; mv[M_MODT] = rnd() % 4;
        mv[M_KEYS] = rnd() & 1; mv[M_SPLIT] = 48 + rnd() % 30; mv[M_XFADE] = rnd() % 25; mv[M_OCT1] = (int)(rnd() % 3) - 1; mv[M_OCT2] = (int)(rnd() % 3) - 1; mv[M_KMOD] = rnd() % 3;
        for (unsigned pg = 1; pg <= 3; ++pg) {
            mv[vm(pg, VF_ON)] = (rnd() % 3) != 0; mv[vm(pg, VF_SPLIT)] = rnd() % 128; mv[vm(pg, VF_XFADE)] = rnd() % 128;
            mv[vm(pg, VF_GREY)] = pg == 1 ? (int)(rnd() & 1) : (int)(rnd() % 201) - 100;
#ifdef V24
            mv[vm(pg, VF_RET)] = rnd() % 128;            // held: the return must change nothing
#else
            mv[vm(pg, VF_RET)] = 0; rnd();
#endif
        }
        const int own2 = rnd() & 1; lay_frames[1] = own2 ? 40000u : 0u;
        IlVoice* v = &vs[c % 6]; for (unsigned i = 0; i < sizeof *v / 4; ++i) ((int*)v)[i] = 0;
        Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.rate = 88200; b.block.out = outb;
        b.block.values = params_; b.block.state = v; b.more = mv; b.more_count = (rnd() % 8) ? MORES : 41u;
        const int note = 36 + rnd() % 60; b.block.velocity = (int)((rnd() % 128) << 24);
        unsigned st = 1u << 26; for (int k = 0; k < note - 69; ++k) st = (unsigned)((unsigned long long)st * 1059463u / 1000000u); for (int k = 0; k < 69 - note; ++k) st = (unsigned)((unsigned long long)st * 1000000u / 1059463u);
        b.block.step = st;
        for (int blk = 0; blk < 50; ++blk) {
            b.block.events = blk == 0 ? (OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS) : blk == 30 ? OP1F_VOICE_ENDS : 0;
#ifndef NEG
            if (blk == 30) for (unsigned pg = 1; pg <= 3; ++pg) mv[vm(pg, VF_RET)] = 0;   // key-up with return 0
#endif
            illusions_render(&b.block); unsigned long long h = 1469598103934665603ull; for (int k = 0; k < 256; ++k) { h ^= (unsigned)outb[k]; h *= 1099511628211ull; } fwrite(&h, 8, 1, f); ++blocks; if (blk >= 30) ++after;
        }
    }
    fclose(f); printf("%d cases, %ld blocks (%ld after key-up)\n", cases, blocks, after); return 0;
}
