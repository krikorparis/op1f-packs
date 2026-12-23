// fuzz_imp.cpp (v0.33h): il_imp_feed_m (illusions_imp_bfin.h) against il_imp_feed_c, in the Blackfin simulator: random
// clips (noise, full-scale squares and extremes, sines, silence, bursts) through the three paths at every DRIVE, sample
// times 30..99, random chunks and strides 1 / 2, then il_imp_finish. Same codes, same count, same IlImp, bit for bit.
static unsigned divs;
#define IL_IMP_DIV_HOOK (++divs)
#define IL_ASM
#include "illusions_dsp.h"
#include "illusions_imp_bfin.h"
extern "C" void out_int(unsigned);
static unsigned seed = 12345u;
static unsigned rnd() { seed = seed * 1664525u + 1013904223u; return seed >> 8; }
static unsigned um(unsigned a, unsigned b) { return a - il_udiv(a, b) * b; }   // no library division in the simulator
enum { LEN = 3000 };
static short clip[2 * LEN]; static unsigned char oc[LEN + 64], oa[LEN + 64]; static IlImp mc, ma;
static int feed_c_finish(IlImp* m, unsigned char* o) { const short z = 0; int n = 0; for (int j = 0; j < 12; ++j) n += il_imp_feed_c(m, &z, 0, 1, o + n); return n; }
#ifndef CASES
#define CASES 60
#endif
#ifndef SEED
#define SEED 1
#endif
int main() {
    seed = SEED * 2654435761u;
    unsigned bad = 0, first = 0xffffffffu, codes = 0, cases = 0, paths[3] = {0, 0, 0};
    for (int c = 0; c < CASES; ++c) {
        const int path = (int)(um(rnd(), 3u)), level = (int)(um(rnd(), 31u)) - 12, st = 30 + (int)(um(rnd(), 70u)), kind = (int)(um(rnd(), 6u));
        const int len = 1 + (int)(um(rnd(), LEN)), stride = 1 + (int)(um(rnd(), 2u));
        const int amp = (int)(um(rnd(), 32768u)); const unsigned per = 2u + um(rnd(), 200u);
        for (int i = 0; i < len * stride; ++i) {
            int v;
            if (kind == 0) v = (int)(rnd() & 0xffffu) - 32768;                               // full-scale noise
            else if (kind == 1) v = il_udiv((unsigned)i, per) & 1u ? 32767 : -32768;                // extremes, squares
            else if (kind == 2) { unsigned ph = um((unsigned)i, per); v = (int)il_udiv(ph * 2u * (unsigned)amp, per) - amp; }   // a saw
            else if (kind == 3) v = 0;
            else if (kind == 4) v = il_udiv((unsigned)i, 400u) & 1u ? (int)(rnd() & 0xffffu) - 32768 : 0;   // bursts (COMP jumps)
            else v = (int)um(rnd(), 2u * (unsigned)amp + 1u) - amp;
            clip[i] = (short)v;
        }
        il_imp_begin(&mc, path, level, st); il_imp_begin(&ma, path, level, st);
        if (path == IL_PATH_COMP && um(rnd(), 3u) == 0u) {    // the COMP's division (never reached by real clips, see PROGRESS): a state far off
            mc.gain = ma.gain = (int)um(rnd(), 60000u); mc.irect = ma.irect = IL_IMIN_Q20 + (int)um(rnd(), 90000000u);
        }
        int nc = 0, na = 0, pos = 0;
        while (pos < len) {
            int take = 1 + (int)(um(rnd(), 700u)); if (take > len - pos) take = len - pos;
            nc += il_imp_feed_c(&mc, clip + pos * stride, stride, take, oc + nc);
            na += il_imp_feed(&ma, clip + pos * stride, stride, take, oa + na);
            pos += take;
        }
        nc += feed_c_finish(&mc, oc + nc); na += il_imp_finish(&ma, oa + na);
        int same = nc == na;
        for (int i = 0; same && i < nc; ++i) same = oc[i] == oa[i];
        for (unsigned i = 0; same && i < sizeof(IlImp) / 4u; ++i) same = ((int*)&mc)[i] == ((int*)&ma)[i];
        if (!same) { ++bad; if (first == 0xffffffffu) first = (unsigned)c; }
        codes += (unsigned)nc; ++cases; ++paths[path];
    }
    out_int(cases); out_int(bad); out_int(first); out_int(codes); out_int(divs); out_int(paths[0]); out_int(paths[1]); out_int(paths[2]);
    return 0;
}
