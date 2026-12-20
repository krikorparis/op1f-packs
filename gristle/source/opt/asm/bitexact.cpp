// bitexact.cpp (Gristleizer v0.1.5; v0.1.6: WIDE, the level cap's state in GzState): renders the same blocks through two builds of gristle_dsp.h and compares every
// output sample and the whole GzState after every block.
//   computer:  REF_H = v0.1.4's gristle_dsp.h, NEW_H = v0.1.5's (C): the refactor changed nothing
//   simulator: REF_H = NEW_H = v0.1.5's, the second with GZ_ASM (gen_bfin.py's assembly linked): the assembly is the C
// Cases: CASES drawn from the grid below (mode, wave, DRIVE, BIAS, DEPTH, MIX, SPEED, the clock) with a seed; each runs
// BLOCKS blocks, with the values moved twice on the way (MIX and DRIVE ramps, the lock switched, the tempo changed), block
// lengths of 64 and now and then 0..63, and one of 7 input signals a case.
#ifndef CASES
#define CASES 64
#endif
#ifndef BLOCKS
#define BLOCKS 24
#endif
#ifndef FIRST
#define FIRST 0
#endif
namespace ref_ {
#include REF_H
}
#undef GRISTLE_DSP_H
#undef GRISTLE_TABLES_H
#ifdef NEW_ASM
#define GZ_ASM 1
#endif
namespace new_ {
#include NEW_H
}
#ifdef __bfin__
extern "C" void out_int(int);
static void say(int v) { out_int(v); }
#else
#include <stdio.h>
static void say(int v) { printf("%d\n", v); }
#endif

static unsigned rng;
static unsigned rnd() { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
static unsigned below(unsigned n) { return ((rnd() >> 12) * n) >> 12; }     // 0 .. n-1, n < 2^19 (no division)
static int pick(const int* a, int n) { return a[below((unsigned)n)]; }

// an integer sine (parabola), amplitude a (Q31 of full scale >> 0), phase p (Q16 a cycle)
static int psin(unsigned p, int a) {
    int x = (int)(p & 0xffffu) - 32768;                       // -32768 .. 32767
    int y = (x < 0 ? -x : x);
    int s = ((32768 - y) * y) >> 13;                          // 0 .. 32768 at 16384
    if (x > 0) s = -s;
    return (s * (a >> 16)) << 1;
}
static int sig(int type, int c, unsigned n) {
    switch (type) {
    case 0: return psin(n * (c ? 557u : 1013u), 1932735283);                  // 0.9 / 0.9
    case 1: return (int)(rnd() << 8) ^ (int)(rnd() << 1);                     // noise, full scale
    case 2: return (((n * (c ? 1771u : 720u)) >> 16) & 1u) ? 2126008811 : -2126008811;   // square 0.99
    case 3: return 0;
    case 4: return psin(n * (c ? 301u : 211u), 2147483647);                  // full scale
    case 5: { int a = 2147483647 >> ((n >> 9) & 15u); return psin(n * 3301u, a); }   // bursts
    default: return 214748364 + (int)((rnd() & 0xffffu) << 10);              // DC + noise
    }
}

static const int MODES[] = {0, 1}, WAVES[] = {0, 1, 2, 3}, DRIVES[] = {0, 120, 500, 777, 1000};
static const int BIASES[] = {0, 300, 620, 719, 850, 1000}, DEPTHS[] = {0, 333, 600, 1000}, MIXES[] = {1000, 1000, 500, 0, 999};
static const int SPEEDS[] = {0, 1, 1800, 3600, 6000, 8000};

static ref_::GzState rs;
static new_::GzState ns;
static int lr[64], rr[64], ln[64], rn[64];

int main() {
    unsigned blocks = 0, frames_all = 0, bad = 0, bad_state = 0, first_bad = 0xffffffffu;
    for (int cs = FIRST; cs < FIRST + CASES; ++cs) {
        rng = 0x9e3779b9u * (unsigned)(cs + 1);
        ref_::GzValues rv; new_::GzValues nv;
        rv.speed = pick(SPEEDS, 6); rv.depth = pick(DEPTHS, 4); rv.bias = pick(BIASES, 6); rv.mix = pick(MIXES, 5);
        rv.wave = pick(WAVES, 4); rv.mode = pick(MODES, 2); rv.shape = ref_::GZ_SHAPE_FIXED; rv.drive = pick(DRIVES, 5);
        if ((cs & 7) == 3) rv.speed = (int)(below(8001u));
        if ((cs & 7) == 5) rv.bias = (int)(below(1001u));
        rv.wide = (cs & 3) == 1 ? 1 : 0;                         // v0.1.6: SPEED's WIDE range in a quarter of the cases
        ref_::GzClock rc; rc.lock = (int)(below(3u)) == 0 ? 0 : 1; rc.div = (int)(below(7u)); rc.group = (int)(below(3u));
        rc.phase = (int)(below(4u)); rc.period = 30000000u + ((rnd() & 0xffffffu) << 2); rc.playing = (int)(rnd() & 1u);
        rc.notes = 0;                                            // v0.1.7: no tape place (BARS gone)
        if ((cs & 15) == 9) rc.period = 0;
        int type = (int)below(7u);
        rs.magic = 0; ns.magic = 0;
        unsigned n = 0;
        for (int b = 0; b < BLOCKS; ++b) {
            if (b == BLOCKS / 3 || b == (2 * BLOCKS) / 3) {      // the values moved
                rv.mix = pick(MIXES, 5); rv.drive = pick(DRIVES, 5); rv.depth = pick(DEPTHS, 4);
                rv.bias = (int)(below(1001u)); rv.speed = (int)(below(8001u));
                if (rnd() & 1u) rv.wave = pick(WAVES, 4);
                if ((rnd() & 3u) == 0) rc.lock = !rc.lock;
                if ((rnd() & 7u) == 0) rv.wide = !rv.wide;          // v0.1.6
                if (rnd() & 1u) rc.period = 30000000u + ((rnd() & 0xffffffu) << 2);
                rc.div = (int)(below(7u));
            }
            if ((rnd() & 7u) == 0) rc.notes += 1u;
            rc.playing = (rnd() & 15u) ? rc.playing : !rc.playing;
            unsigned fr = (below(10u)) == 0 ? below(64u) : 64u;
            for (unsigned i = 0; i < 64; ++i) {
                int a = sig(type, 0, n + i), c = sig(type, 1, n + i);
                lr[i] = ln[i] = a; rr[i] = rn[i] = c;
            }
            n += fr;
            nv.speed = rv.speed; nv.depth = rv.depth; nv.bias = rv.bias; nv.mix = rv.mix; nv.wave = rv.wave;
            nv.mode = rv.mode; nv.shape = rv.shape; nv.drive = rv.drive; nv.wide = rv.wide;
            new_::GzClock nc; nc.lock = rc.lock; nc.div = rc.div; nc.group = rc.group; nc.phase = rc.phase;
            nc.period = rc.period; nc.playing = rc.playing; nc.notes = rc.notes;
            ref_::gz_block_clock(&rs, lr, rr, fr, &rv, &rc);
            new_::gz_block_clock(&ns, ln, rn, fr, &nv, &nc);
            ++blocks; frames_all += fr;
            int diff = 0;
            for (unsigned i = 0; i < 64; ++i) if (lr[i] != ln[i] || rr[i] != rn[i]) ++diff;
            if (diff) { ++bad; if (first_bad == 0xffffffffu) first_bad = (unsigned)cs * 1000u + (unsigned)b; }
            const int* p = (const int*)&rs; const int* q = (const int*)&ns;
            int sd = 0;
            for (unsigned i = 0; i < sizeof rs / 4; ++i) if (p[i] != q[i]) sd = 1;
            if (sd) { ++bad_state; if (first_bad == 0xffffffffu) first_bad = (unsigned)cs * 1000u + (unsigned)b + 500u; }
        }
    }
    say((int)blocks); say((int)frames_all); say((int)bad); say((int)bad_state); say((int)first_bad);
    return 0;
}
