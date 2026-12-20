// bitexact.cpp (v0.12): v0.11's rm_block_clock (C) against v0.12's (with the assembly on the Blackfin), random sessions:
// every output sample and every state word before the carrier arrays. Then the channel pass alone, assembly against
// its C, on random states, ramps and inputs (fuzz). Prints its counts through out_int (simulator) or printf (host).
extern "C" void ref_block(void*, int*, int*, unsigned, const int*, const int*, const int*);
extern "C" void new_block(void*, int*, int*, unsigned, const int*, const int*, const int*);
extern "C" unsigned ref_state_bytes(void), new_state_bytes(void), ref_tc_offset(void), new_tu_offset(void);
extern "C" void new_chan(void*, int*, const int*, unsigned, int, int*, int, int, int, int, int, int, int*);
extern "C" unsigned new_hot(void*);
extern "C" void new_chan_c(void*, int*, const int*, unsigned, int, int, int, int, int, int, int*);
#ifdef HOST
#include <stdio.h>
static void say(int v) { printf("%d\n", v); }
#else
extern "C" void out_int(int);
static void say(int v) { out_int(v); }
extern "C" void* memcpy(void* d, const void* s, unsigned n) { unsigned char* p = (unsigned char*)d; const unsigned char* q = (const unsigned char*)s; while (n--) *p++ = *q++; return d; }
extern "C" void* memset(void* d, int c, unsigned n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
#endif
#ifndef BLOCKS
#define BLOCKS 400
#endif
#ifndef CASES
#define CASES 48
#endif
#ifndef FUZZ
#define FUZZ 4000
#endif
static unsigned rng = 12345;
static unsigned rnd() { rng = rng * 1664525u + 1013904223u; return rng ^ (rng >> 15); }
static int rr(int lo, int hi) { return lo + (int)(rnd() % (unsigned)(hi - lo + 1)); }
static int sa[1024], sb[1024];                     // states (words)
static int l1[64], r1[64], l2[64], r2[64], ext[128];
static const int MIXES[] = {0, 1, 3, 5, 6, 7, 9, 11, 20, 50, 70, 90, 99, 100};
static int fill(int* l, int* r, int kind, unsigned* ph, int same) {
    for (int k = 0; k < 64; ++k) {
        int v;
        *ph += 987654u + (unsigned)kind * 77777u;
        switch (kind) {
            case 0: v = 0; break;
            case 1: v = (int)(*ph) >> 3; break;                                  // saw, -12 dB
            case 2: v = ((*ph >> 26) & 1) ? 0x7fffffff : (int)0x80000000; break; // full-scale square
            case 3: v = (int)rnd(); break;                                       // full-scale noise
            case 4: v = (int)(*ph) >> 1; break;                                   // saw -6 dB
            default: v = ((int)rnd()) >> 8; break;                               // quiet noise
        }
        l[k] = v; r[k] = same ? v : (kind == 2 ? -v - 1 : (int)rnd() >> rr(0, 6));
    }
    return 0;
}
int main() {
    int bad_out = 0, bad_state = 0, words = 0, hot_blocks = 0, mono_blocks = 0;
    unsigned samples = 0;
    unsigned tco = ref_tc_offset() / 4, tuo = new_tu_offset() / 4;
    if (tco != tuo || new_state_bytes() > 4096u) { say(-1); return 1; }
    for (int c = 0; c < CASES; ++c) {
        for (int i = 0; i < 1024; ++i) sa[i] = sb[i] = 0;
        int v[11] = {rr(0, 8000), 100, rr(0, 1000), rr(0, 100), rr(0, 100), rr(0, 1), rr(0, 1), 0, 0, 0, 0};   // v0.13: sine, NORMAL/IN_CARRIER; v0.15: 11 words (note_inc, not read in LO / HI)
        int clk[6] = {0, 2, 0, 0, 0, 0};
        unsigned ph = rnd();
        int kind = c % 6, same = (c / 6) % 2, use_ext = (c / 12) % 2, frames = 64;
        int mono = c >= 40;                               // v0.12: held mono, INT, no offset: the shortcut
        if (mono) { same = 1; use_ext = 0; }
        if (c >= 24) v[4] = 100;                          // the rails: DRIVE 100
        for (int b = 0; b < BLOCKS; ++b) {
            if (rnd() % 16 == 0) v[1] = MIXES[rnd() % 14];
            if (rnd() % 24 == 0) v[4] = rr(0, 100);
            if (rnd() % 32 == 0 && !mono) v[7] = (rnd() % 3) ? 0 : rr(0, 100);       // OFFSET
            if (rnd() % 20 == 0) v[0] = rr(0, 8000);
            if (rnd() % 40 == 0) { v[5] ^= 1; v[6] = rr(0, 1); }
            if (rnd() % 50 == 0) { clk[0] = rr(0, 1); clk[1] = rr(0, 6); clk[2] = rr(0, 2); clk[3] = clk[0] ? rr(0, 1) : 0;   /* v0.13: NOTES now acts on the free LFO too (Krikor): v0.12's sound only while locked */ clk[4] = (unsigned)rr(1, 3000) << 18; }
            if (rnd() % 13 == 0) clk[5] += 1;
            if (rnd() % 64 == 0) kind = rr(0, 5);
            if (rnd() % 97 == 0 && !mono) same ^= 1;
            frames = (rnd() % 50 == 0) ? rr(1, 64) : 64;
            fill(l1, r1, kind, &ph, same);
            for (int k = 0; k < 64; ++k) { l2[k] = l1[k]; r2[k] = r1[k]; }
            for (int k = 0; k < 128; ++k) ext[k] = (rnd() % 3) ? ((int)rnd()) >> rr(0, 4) : ((rnd() & 1) ? 0x7fffffff : (int)0x80000000);
            const int* e = (use_ext && (rnd() % 30)) ? ext : 0;
            v[9] = e ? 1 : 0;                              // v0.13: IN_CARRIER is v0.12's EXT
            ref_block(sa, l1, r1, (unsigned)frames, v, e, clk);
            new_block(sb, l2, r2, (unsigned)frames, v, e, clk);
            for (int k = 0; k < frames; ++k) { if (l1[k] != l2[k]) ++bad_out; if (r1[k] != r2[k]) ++bad_out; }
            samples += 2u * (unsigned)frames;
            for (unsigned i = 1; i < tco; ++i) { ++words; if (sa[i] != sb[i]) ++bad_state; }   // word 0 is the magic
            hot_blocks += new_hot(sb); if (mono && b > 256) ++mono_blocks;
        }
    }
    say((int)samples); say(bad_out); say(words); say(bad_state); say(hot_blocks); say(mono_blocks);
    // ---- fuzz: the channel pass alone, the dispatcher against rm_channel_c
    int fz_bad = 0, fz_runs = 0, fz_fallback = 0;
    static int ca[6], cb[6], aa[64], ab[64], tu[64], du[64];
    for (int t = 0; t < FUZZ; ++t) {
        int ext_on = rr(0, 1);
        for (int i = 0; i < 6; ++i) ca[i] = cb[i] = 0;
        ca[0] = cb[0] = rr(-114688, 114688); ca[1] = cb[1] = rr(-230000, 230000);
        ca[2] = cb[2] = rr(-480000, 500000); ca[3] = cb[3] = rr(-1000000, 1000000);
        ca[4] = cb[4] = rr(-131072, 131072); ca[5] = cb[5] = rr(-131072, 131072);
        int mode = rr(0, 3);
        for (int k = 0; k < 64; ++k) {
            int x = (int)rnd();
            if (mode == 1) x = (rnd() & 1) ? 0x7fffffff : (int)0x80000000;
            if (mode == 2) x >>= rr(0, 12);
            if (mode == 3) x = (k & 1) ? 0x7fffffff : (int)0x80000000;
            aa[k] = ab[k] = x;
            tu[k] = ext_on ? 33 - rr(-32746, 32746) : 33 - rr(-29011, 29011);
            if (ext_on && rnd() % 4 == 0) tu[k] = (rnd() & 1) ? 33 + 32746 : 33 - 32746;
        }
        int f0 = rr(-60, 32767), ft = rr(10, 32758);
        if (rnd() % 3 == 0) f0 = rr(1, 40), ft = rr(1, 40);
        int fs = (ft - f0) >> 6;
        int g0 = rr(256, 8789), gt = rr(256, 8789), gs = (gt - g0) >> 6;
        int c0 = rr(2360, 16384), ct = rr(2360, 16384), cs = (ct - c0) >> 6;
        int n = (rnd() % 8 == 0) ? rr(1, 64) : 64;
        int pa = rr(0, 500000), pb = pa;
        int fe = f0 + (n - 1) * fs; if (!(f0 >= 1 && f0 <= 32767 && fe >= 1 && fe <= 32767)) ++fz_fallback;
        int hot = rr(0, 1), use_dup = !ext_on && rr(0, 1);
        for (int k = 0; k < 64; ++k) du[k] = 0x5a5a5a5a;
        new_chan(cb, ab, tu, (unsigned)n, ext_on | (hot << 1), use_dup ? du : 0, f0, fs, g0, gs, c0, cs, &pb);
        new_chan_c(ca, aa, tu, (unsigned)n, f0, fs, g0, gs, c0, cs, &pa);
        int bad = pa != pb;
        for (int i = 0; i < 6; ++i) bad |= ca[i] != cb[i];
        for (int k = 0; k < 64; ++k) bad |= aa[k] != ab[k];
        for (int k = 0; k < 64; ++k) bad |= use_dup ? (k < n ? du[k] != aa[k] : du[k] != 0x5a5a5a5a) : du[k] != 0x5a5a5a5a;
        fz_bad += bad; ++fz_runs;
    }
    say(fz_runs); say(fz_fallback); say(fz_bad);
    return 0;
}
