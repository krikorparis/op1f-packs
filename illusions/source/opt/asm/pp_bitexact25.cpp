// pp_bitexact25.cpp (v0.25): the card's render, every PLAY MODE with loops and fades, against v0.24: build twice
// (-I pack/illusions = v0.24, -I _stage/v025_wip = v0.25), each writes a hash a block; equal files = the same sound.
// A fwdbwd layer gets fade 0 (v0.25 must then be v0.24); -DNEG keeps its random fade (the files must then differ).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "illusions.cpp"
static unsigned short canv[2][480 * 256];
static unsigned short* cur;
static int params_[8] = {64, 20, 7, 50, 34, 0, 0, 0}, mores_[64];
static unsigned char pool_mem[2 * REGION + 64];
#include "stubs.inc"
static IlVoice vs[6]; static int outb[256], mv[64];
static unsigned rs = 4242; static unsigned rnd() { rs = rs * 1664525u + 1013904223u; return rs >> 8; }
static void setpos(int layer, int field, unsigned fr) { mv[mi(layer, field)] = (int)(fr >> 8); mv[mi(layer, field) + 1] = (int)(fr & 255u); }
int main(int argc, char** argv) {
    FILE* f = fopen(argv[1], "wb"); const int cases = argc > 2 ? atoi(argv[2]) : 20000;
    pool = pool_mem; unsigned seed = 1;
    const unsigned NF[2] = {30000u, 40000u};
    for (unsigned l = 0; l < 2; ++l) {
        unsigned char* d = pool_mem + l * REGION + HEAD;
        for (unsigned i = 0; i < NF[l]; ++i) { seed = seed * 1103515245u + 12345u; d[i] = (unsigned char)(((seed >> 16) & 254u) + 1u); }
        lay_st[l] = l ? 40 : 34; lay_stereo[l] = 0; lay_frames[l] = NF[l];
    }
    long blocks = 0, pp = 0;
    for (int c = 0; c < cases; ++c) {
        for (int i = 0; i < 64; ++i) mv[i] = 0;
        for (unsigned i = 0; i < (unsigned)MORES; ++i) mv[i] = IL_MORE_START[i];
        params_[0] = rnd() % 100; params_[1] = rnd() % 41; params_[2] = rnd() % 100; params_[3] = rnd() % 101;
        mv[M_MOD] = (rnd() % 3) == 0 ? rnd() % 101 : 0; mv[M_MODT] = rnd() % 4;
        mv[M_KEYS] = (rnd() % 4) == 0; mv[M_SPLIT] = 48 + rnd() % 30; mv[M_XFADE] = rnd() % 25;
        const int own2 = rnd() & 1; lay_frames[1] = own2 ? NF[1] : 0u;
        for (int l = 0; l < 2; ++l) {
            const unsigned n = NF[l];
            const int mode = rnd() % 3; mv[vi(l, V_MODE)] = mode;
            mv[vi(l, V_VOL)] = (rnd() % 4) == 0 ? (int)(rnd() % 74) : 49;
            mv[vi(l, V_TUNE)] = (rnd() % 3) == 0 ? (int)(rnd() % 2401) - 1200 : 0;
            unsigned s = (rnd() % 4) == 0 ? rnd() % (n / 4) : 0u, e = (rnd() % 4) == 0 ? n - 1 - rnd() % (n / 4) : n - 1;
            setpos(l, F_START, s); setpos(l, F_END, e);
            mv[mi(l, F_LOOP)] = (rnd() % 5) != 0;
            unsigned ls = rnd() % n, le = rnd() % n; if (ls > le) { unsigned t = ls; ls = le; le = t; }
            if (rnd() % 6 == 0) le = ls + rnd() % 4;              // tiny loops, a span of one frame
            if (rnd() % 6 == 0) le = n - 1;                       // loop to the end (no room after it)
            if (rnd() % 6 == 0) ls = 0;                           // loop from the start (no room before it)
            setpos(l, F_LSTART, ls); setpos(l, F_LEND, le);
            int fade = (rnd() % 3) ? (int)(rnd() % 101) : 0;
#ifndef NEG
            if (mode == 2) fade = 0;
#endif
            if (mode == 2 && fade) ++pp;
            mv[M_FADE + l] = fade;
        }
        IlVoice* v = &vs[c % 6]; for (unsigned i = 0; i < sizeof *v / 4; ++i) ((int*)v)[i] = 0;
        Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.rate = 88200; b.block.out = outb;
        b.block.values = params_; b.block.state = v; b.more = mv; b.more_count = MORES;
        const int note = 36 + rnd() % 60; b.block.velocity = (int)((rnd() % 128) << 24);
        unsigned st = 1u << 26; for (int k = 0; k < note - 69; ++k) st = (unsigned)((unsigned long long)st * 1059463u / 1000000u); for (int k = 0; k < 69 - note; ++k) st = (unsigned)((unsigned long long)st * 1000000u / 1059463u);
        b.block.step = st;
        const int nb = 60 + rnd() % 200;
        for (int blk = 0; blk < nb; ++blk) {
            b.block.events = blk == 0 ? (OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS) : blk == nb - 20 ? OP1F_VOICE_ENDS : 0;
            illusions_render(&b.block); unsigned long long h = 1469598103934665603ull; for (int k = 0; k < 256; ++k) { h ^= (unsigned)outb[k]; h *= 1099511628211ull; } fwrite(&h, 8, 1, f); ++blocks;
        }
    }
    fclose(f); printf("%d cases, %ld blocks, %ld fwdbwd layers with a fade\n", cases, blocks, pp); return 0;
}
