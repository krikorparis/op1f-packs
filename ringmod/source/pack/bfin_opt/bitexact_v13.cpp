// bitexact_v13.cpp (v0.13): the new features, assembly against C. v0.13 built twice for the Blackfin: with RM_ASM
// (the assembly: channel, carrier modes 0-3 with the three waves, rm_take_bfin, the division) and without (the C
// reference compiled for the Blackfin). Random sessions over every setting: SOURCE 0..4 with stereo live input (some
// full scale, some mono), carrier and LFO waves, RANGE +LO / LO / HI / SYNC with its divisions and groups, PHASE RST's
// 8 settings with the tape starting and stopping, v0.15: RANGE NOTE with random notes and ratios (or none heard), the LFO lock, DRIVE 0..100, OFFSET, MIX, frames 1..64. Every output
// sample and every state word compared. Prints: samples, samples that differ, state words, that differ.
extern "C" void new_block(void*, int*, int*, unsigned, const int*, const int*, const int*);
extern "C" void c13_block(void*, int*, int*, unsigned, const int*, const int*, const int*);
extern "C" unsigned new_state_bytes(void);
extern "C" unsigned new_note_inc(int note, int ratio);   // v0.15: rm_note_inc (RANGE NOTE's carrier step)
#ifdef HOST
#include <stdio.h>
static void say(int v) { printf("%d\n", v); }
#else
extern "C" void out_int(int);
static void say(int v) { out_int(v); }
extern "C" void* memcpy(void* d, const void* s, unsigned n) { unsigned char* p = (unsigned char*)d; const unsigned char* q = (const unsigned char*)s; while (n--) *p++ = *q++; return d; }
extern "C" void* memset(void* d, int c, unsigned n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
#endif
extern "C" unsigned new_rails_offset(void);
// v0.15: -DV14_ONLY keeps RANGE to v0.14's 0..2 (run_sim_v15old.sh: v0.15 against v0.14c's C, every setting of v0.14)
#ifdef V14_ONLY
#define RANGE_TOP 2
#else
#define RANGE_TOP 3
#endif
static unsigned rng = 98765;
static unsigned rnd() { rng = rng * 1664525u + 1013904223u; return rng ^ (rng >> 15); }
static int rr(int lo, int hi) { return lo + (int)(rnd() % (unsigned)(hi - lo + 1)); }
static int sa[1024], sb[1024], l1[64], r1[64], l2[64], r2[64], ext[128];
int main() {
    unsigned samples = 0; int bad = 0, words = 0, bad_state = 0;
    unsigned n = new_state_bytes() / 4, RAILS_W = new_rails_offset() / 4;
    for (int c = 0; c < CASES; ++c) {
        for (int i = 0; i < 1024; ++i) sa[i] = sb[i] = 0;
        int v[11] = { rr(0, 8000), rr(0, 100), rr(0, 1000), rr(0, 100), rr(0, 100), rr(0, RANGE_TOP), rr(0, 2), 0, rr(0, 1), rr(0, 4), 0 };   // v0.15: RANGE 0..3 (NOTE), v[10] the note's step
        int clk[6] = { rr(0, 1), rr(0, 6), rr(0, 2), rr(0, 1), rr(0, 1) ? (rr(20, 3000) << 18) : 0, 0 };
        unsigned ph = rnd(); int loud = c & 1, monoin = (c >> 1) & 1;
        for (int b = 0; b < BLOCKS; ++b) {
            if (rnd() % 20 == 0) v[0] = rr(0, 8000);
            if (rnd() % 16 == 0) v[1] = rr(0, 100);
            if (rnd() % 24 == 0) v[4] = rr(0, 100);
            if (rnd() % 30 == 0) v[5] = rr(0, RANGE_TOP);
            if (rnd() % 10 == 0) v[10] = (rnd() % 8) ? (int)new_note_inc(rr(0, 127), rr(0, 10)) : 0;   // v0.15: a note (or none heard yet)
            if (rnd() % 30 == 0) v[6] = rr(0, 2);
            if (rnd() % 32 == 0) v[7] = (rnd() % 3) ? 0 : rr(0, 100);
            if (rnd() % 30 == 0) v[8] = rr(0, 1);
            if (rnd() % 25 == 0) v[9] = rr(0, 4);
            if (rnd() % 40 == 0) { clk[0] = rr(0, 1); clk[3] = rr(0, 1); }
            if (rnd() % 60 == 0) clk[4] = rr(0, 1) ? (rr(20, 3000) << 18) : 0;
            if (rnd() % 13 == 0) clk[5] += 1;
            int frames = (rnd() % 40 == 0) ? rr(1, 64) : 64;
            for (int k = 0; k < 64; ++k) {
                ph += 987654u; int s = loud ? ((rnd() % 7) ? (int)ph : 0x7fffffff) : ((int)ph >> 3);
                l1[k] = l2[k] = s; r1[k] = r2[k] = (rnd() % 2) ? s : (int)rnd() >> rr(0, 5);
                int e = (rnd() % 5) ? ((int)rnd()) >> rr(0, 4) : ((rnd() & 1) ? 0x7fffffff : (int)0x80000000);
                ext[2 * k] = e; ext[2 * k + 1] = monoin ? e : (int)rnd() >> rr(0, 3);
            }
            const int* e = (rnd() % 12) ? ext : 0;
            new_block(sa, l1, r1, (unsigned)frames, v, e, clk);
            c13_block(sb, l2, r2, (unsigned)frames, v, e, clk);
            for (int k = 0; k < frames; ++k) { if (l1[k] != l2[k]) ++bad; if (r1[k] != r2[k]) ++bad; }
            samples += 2u * (unsigned)frames;
            for (unsigned i = 1; i < n; ++i) { if (i >= RAILS_W && i < RAILS_W + 3) continue; ++words; if (sa[i] != sb[i]) ++bad_state; }   // rails, rail_n, hot: the assembly's own counts (only the cost)
        }
    }
    say((int)samples); say(bad); say(words); say(bad_state);
    return 0;
}
