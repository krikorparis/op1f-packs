// bench8 (v0.8): CYCLES a mono render in the simulator, two layers playing, LAYER MIX 50: RESO 0; RESO 40; pp fwd; a held
// fade (gain 0); VOLUME +12 dB; +24 dB with pp fwd; v0.10: a short loop (300 frames) with a 100 % crossfade, fwd and bwd
// (the oscillators always in the crossfade). Each: the average over 32 blocks after 8, then the peak.
#include "illusions_dsp.h"
extern "C" unsigned cycles_now(void);
extern "C" void out_int(int);
extern "C" void* memcpy(void* d, const void* s, unsigned n) { unsigned char* p = (unsigned char*)d; const unsigned char* q = (const unsigned char*)s; while (n--) *p++ = *q++; return d; }
extern "C" void* memset(void* d, int c, unsigned n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
static unsigned char mono[30000];
static int out[256];
static IlVoice v; static IlBlock b;
static unsigned rng = 1;
static unsigned rnd() { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
static int run(int res, int mode, int quiet, int vol = 49, int fade = 0) {
    for (unsigned i = 0; i < sizeof v / 4; ++i) ((int*)&v)[i] = 0;
    for (unsigned i = 0; i < sizeof b / 4; ++i) ((int*)&b)[i] = 0;
    b.layer[0].data = mono; b.layer[0].frames = 30000; b.layer[0].st = 34; b.layer[0].play_end = 30000;
    b.layer[0].loop_start = 100; b.layer[0].loop_end = 20000; b.layer[0].mode = mode;
#ifdef IL_HAS_FADE
    b.layer[0].fade = (unsigned)fade; b.layer[0].loop_start = 8000; b.layer[0].loop_end = 8000 + (fade ? 300 : 12000);
#endif
    il_copy(&b.layer[1], &b.layer[0], sizeof b.layer[0]);
    b.step = 21426141u; b.freq = 70; b.res = res; b.track = 2; b.mix = 50; b.detune = 7; b.vol[0] = b.vol[1] = vol;
    il_begin(&v, 0, 0, 0);
    unsigned total = 0, peak = 0;
    for (int blk = 0; blk < 40; ++blk) {
        b.quiet = quiet && blk >= 2;
        const unsigned t0 = cycles_now();
        il_render(&v, &b, out, 128);
        const unsigned t1 = cycles_now();
        if (blk >= 8) { total += t1 - t0; if (t1 - t0 > peak) peak = t1 - t0; }
    }
    out_int((int)(total / 32u)); return (int)peak;
}
int main() {
    for (unsigned i = 0; i < sizeof mono; ++i) mono[i] = (unsigned char)((rnd() & 254) + 1);
    out_int(run(0, 0, 0)); out_int(run(40, 0, 0)); out_int(run(40, 2, 0)); out_int(run(40, 0, 1)); out_int(run(40, 0, 0, 61)); out_int(run(40, 2, 0, 73));
#ifdef IL_HAS_FADE
    out_int(run(40, 0, 0, 49, 100)); out_int(run(40, 1, 0, 49, 100));
#endif
    return 0;
}
