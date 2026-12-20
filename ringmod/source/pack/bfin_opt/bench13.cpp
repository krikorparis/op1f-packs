// bench.cpp: the simulator's CYCLES for rm_block_clock (one 64-frame stereo block), avg over 32 blocks after 8, and peak.
// Cases: 0 mono INT drive 0; 1 mono INT drive 100 (loud); 2 stereo INT (L != R) drive 0; 3 stereo INT drive 100 loud;
// 4 stereo + offset 50; 5 EXT drive 0; 6 EXT drive 100 loud; 7 stereo locked LFO, drive 50
#include "ringmod_dsp.h"   // bench.cpp: one stereo block of rm_block_clock
extern "C" unsigned cycles_now(void);
extern "C" void out_int(int);
extern "C" void* memcpy(void* d, const void* s, unsigned n) { unsigned char* p = (unsigned char*)d; const unsigned char* q = (const unsigned char*)s; while (n--) *p++ = *q++; return d; }
extern "C" void* memset(void* d, int c, unsigned n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
static RmState st;
static int L[64], R[64], E[128];
static unsigned rng = 1;
static int rnd() { rng = rng * 1664525u + 1013904223u; return (int)rng; }
static int run(int c) {
    for (unsigned i = 0; i < sizeof st / 4; ++i) ((int*)&st)[i] = 0;
    RmValues v; v.freq = 4000; v.mix = 70; v.rate = 500; v.amount = 40; v.drive = 0; v.range = 1; v.wave = 0; v.offset = 0; v.cwave = 0; v.source = 0; v.note_inc = 0;
    int loud = 0, stereo = 0; unsigned ph = 0; const int* ext = 0; RmClock clk; clk.lock = 0; clk.div = 2; clk.group = 0; clk.phase = 0; clk.period = 0; clk.notes = 0;
    int monoin = 0;
    if (c == 1 || c == 3 || c == 6) { v.drive = 100; loud = 1; }
    if (c >= 2) stereo = 1;
    if (c == 4) v.offset = 50;
    if (c == 5 || c == 6) { ext = E; v.source = RM_SRC_IN_CARRIER; }
    if (c == 8) { ext = E; v.source = RM_SRC_IN_X_WAVE; }                 // v0.13 cases
    if (c == 9) { ext = E; v.source = RM_SRC_IN_X_WAVE; monoin = 1; stereo = 0; }
    if (c == 10) { ext = E; v.source = RM_SRC_IN_SIG_X_WAVE; }
    if (c == 11) { ext = E; v.source = RM_SRC_SIG_CARRIER; }
    if (c == 12) { ext = E; v.source = RM_SRC_SIG_CARRIER; v.drive = 100; loud = 1; }
    if (c == 13) v.cwave = RM_CWAVE_TRI;
    if (c == 14) v.cwave = RM_CWAVE_TRI;
    if (c == 15) { v.range = RM_RANGE_SLOW; }
    if (c == 16) { clk.phase = RM_PHASE_NOTES; clk.period = 1000u << 18; clk.lock = 1; }
    if (c == 17) { v.range = RM_RANGE_SLOW; v.wave = RM_WAVE_TRI; }
    if (c == 18) { v.range = RM_RANGE_NOTE; v.note_inc = rm_note_inc(48, 5); v.amount = 0; }
    if (c == 19) { v.range = RM_RANGE_NOTE; v.note_inc = rm_note_inc(48, 5); }
    if (c == 7) { v.drive = 50; clk.lock = 1; clk.period = 1000u << 18; }
    unsigned total = 0, peak = 0;
    for (int blk = 0; blk < 300; ++blk) {
        for (int k = 0; k < 64; ++k) {
            ph += 10712235u; int s = ((int)ph >> 1) + (rnd() >> 6);
            if (!loud) s >>= 2;
            L[k] = s; R[k] = stereo ? (s >> 1) + (rnd() >> 4) : s;
            E[2 * k] = rnd() >> 1; E[2 * k + 1] = monoin ? E[2 * k] : rnd() >> 1;
        }
        const unsigned t0 = cycles_now();
        rm_block_clock(&st, L, R, 64, &v, ext, &clk);
        const unsigned t1 = cycles_now();
        if (blk >= 268) { total += t1 - t0; if (t1 - t0 > peak) peak = t1 - t0; }
    }
    out_int((int)(total / 32u)); return (int)peak;
}
int main() { for (int c = 0; c < 20; ++c) out_int(run(c)); return 0; }
