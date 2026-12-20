// fuzz8.cpp (v0.8, the Blackfin simulator): each hand-written routine against its C, on random states and inputs the
// musical cases of bitexact8.cpp do not reach: filter stages pushed past +-2 (the clamp), inputs past the clamps of
// x (+-65535) and of tanh, every cutoff code and resonance, n of 0..128, any held gain; oscillators past their layer's
// end, off, empty layers, loops of one frame, steps over many loop spans, ping-pong at the edges, dir 0, any boost;
// v0.10: loops with their crossfade (0..100 %), FWD and BWD. v0.18: il_line_bf (a boost, FWD / TRIG, no crossfade).
#include "dsp_new.h"
extern "C" void out_int(int);
extern "C" void* memcpy(void* d, const void* s, unsigned n) { unsigned char* p = (unsigned char*)d; const unsigned char* q = (const unsigned char*)s; while (n--) *p++ = *q++; return d; }
extern "C" void* memset(void* d, int c, unsigned n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
// the test's own % (the unit's code has none; the simulator's build links no libgcc)
extern "C" unsigned __umodsi3(unsigned a, unsigned b) { unsigned r = 0; for (int i = 31; i >= 0; --i) { r = (r << 1) | ((a >> i) & 1u); if (r >= b) r -= b; } return r; }
extern "C" int __modsi3(int a, int b) { const unsigned m = __umodsi3(a < 0 ? 0u - (unsigned)a : (unsigned)a, b < 0 ? 0u - (unsigned)b : (unsigned)b); return a < 0 ? -(int)m : (int)m; }
static unsigned rng = 777; static unsigned rnd() { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
static int rr(int m) { return (int)(((rnd() & 0xffffu) * (unsigned)m) >> 16); }                 // 0..m-1
static int big(int lim) { const int v = (int)((((rnd() << 8) ^ rnd()) & 0x7fffffffu) % ((unsigned)lim + 1u)); return rr(2) ? v : -v; }   // -lim..lim
static unsigned char data[2][6000];
static int oA[256], oB[256];
static int words_differ(const void* a, const void* b, unsigned n) { const int* p = (const int*)a; const int* q = (const int*)b; for (unsigned i = 0; i < n / 4; ++i) if (p[i] != q[i]) return 1; return 0; }
int main() {
    for (int l = 0; l < 2; ++l) for (int i = 0; i < 6000; ++i) data[l][i] = (unsigned char)(rr(255) + 1);
    int bad = 0, clamps = 0;
    // 1. the filter
    for (int trial = 0; trial < 3000; ++trial) {
        IlCoef c; il_coef(&c, rr(256), rr(41));
        IlCem fa, fb; int aca, acb;
        const int wide = trial % 3;                                   // 0: inside; 1: around the clamp; 2: past it often
        const int SL = wide == 0 ? (1 << 27) - (1 << 15) : (1 << 27) + (wide == 1 ? (1 << 18) : (1 << 23));
        for (int i = 0; i < 4; ++i) { fa.s[i] = big(SL); fa.t[i] = big((1 << 27) + (1 << 24)); }
        aca = big(1 << 29); il_copy(&fb, &fa, sizeof fa); acb = aca;
        const int n = trial % 7 == 0 ? rr(129) : 128;
        for (int k = 0; k < 256; ++k) oA[k] = oB[k] = 0;
        for (int k = 0; k < n; ++k) { const int xm = trial % 4 == 3 ? 90000 : trial % 4 == 2 ? 65536 : 32767; oA[2 * k + 1] = oB[2 * k + 1] = big(xm); }
        const int gain = trial % 5 == 0 ? rr(32768) : 32767;
        static int wa[22], wb[22];
        IlFiltArgs a; a.f = &fa; a.ac = &aca; a.c = &c; a.out = oA; a.n = n; a.gain = gain; a.tanh = IL_TANH + 512; a.corr = IL_CORR; a.work = wa;
        IlFiltArgs b = a; b.f = &fb; b.ac = &acb; b.out = oB; b.work = wb;
        for (int k = 0; k < 4; ++k) { const int u = ((fa.s[k] >> 15) + 1) >> 1; if (u > 2048 || u < -2048) ++clamps; }
        il_filt_c(&a); il_filt_m(&b);
        if (words_differ(oA, oB, sizeof oA) || words_differ(&fa, &fb, sizeof fa) || aca != acb) { ++bad; out_int(-1000000 - trial); }
    }
    out_int(clamps); out_int(bad);
    // 2. the line: il_line_m (FWD / TRIG, no boost), il_line_x (PLAY MODEs), il_line_b (boost) against their C
    int bad2[4] = {0, 0, 0, 0}, xfades = 0, pps = 0;
    for (int trial = 0; trial < 24000; ++trial) {
        const int kind = trial % 4;                                   // v0.18: 3 il_line_bf
        IlLayer L[2]; IlVoice va, vb; memset(&va, 0, sizeof va);
        for (int o = 0; o < 2; ++o) {
            IlLayer* y = &L[o]; memset(y, 0, sizeof *y);
            const int fr = rr(8) == 0 ? 0 : rr(8) == 0 ? 1 + rr(4) : 1 + rr(5999);
            y->data = data[o]; y->frames = (il_u32)fr;
            if (fr && rr(3)) { y->loop_start = (il_u32)rr(fr); y->loop_end = y->loop_start + 1 + (il_u32)rr(fr - (int)y->loop_start); if (rr(6) == 0) y->loop_end = y->loop_start; }
            y->play_start = fr ? (il_u32)rr(fr) : 0; y->play_end = rr(3) == 0 ? 0 : (il_u32)rr(fr + 50);
            y->mode = kind == 0 || kind == 3 ? (rr(2) ? IL_FWD : IL_TRIG) : (il_u32)rr(5);
            if (y->mode == IL_TRIG) y->loop_start = y->loop_end = 0;
            va.idx[o] = (il_u32)rr(fr + 20); va.frac[o] = (il_u32)rr(65536); va.on[o] = rr(6) != 0; va.dir[o] = rr(3) - 1;
            y->fade = kind != 3 && rr(3) ? (il_u32)rr(101) : 0u;  // v0.10: the loop's crossfade (none for il_line_bf)
            il_xf_of(y, &va, o); il_pp_of(y); if (y->pn[0] | y->pn[1]) ++pps;   // v0.25: fwdbwd turn crossfade
            if (y->xn) ++xfades;
        }
        va.node[0] = big(23000); for (int k = 0; k < 3; ++k) va.bin[0][k] = big(30000);
        memcpy(&vb, &va, sizeof va);
        const il_u32 inc0 = rr(4) == 0 ? (il_u32)rr(1 << 15) << 6 : (il_u32)rr(1 << 16) << 2, inc1 = (il_u32)rr(1 << 16) << (rr(4) == 0 ? 6 : 1);
        const int nfr = trial % 5 == 0 ? rr(43) : 42;
        int ga = rr(32768), gb = rr(32768);
        if (kind >= 2) { const int w = rr(3); if (w != 1) ga = 32768 + rr(500000); if (w != 0) gb = 32768 + rr(500000); }
        for (int k = 0; k < 256; ++k) oA[k] = oB[k] = 0;
        static IlLineArgs a, b;
        a.v = &va; a.x = oA + 1; a.nfr = nfr; a.ga = ga; a.gb = gb; il_osc_args(&a, 0, &L[0], inc0); il_osc_args(&a, 1, &L[1], inc1);
        a.g4[0] = ga >> 4; a.g4[1] = gb >> 4; a.tanh = IL_TANH + 512;
        a.sel = 3 * (a.loop[0] ? (a.xn[0] ? 2 : 1) : 0) + (a.loop[1] ? (a.xn[1] ? 2 : 1) : 0);
        memcpy(&b, &a, sizeof a); b.v = &vb; b.x = oB + 1;
        if (kind == 0) { il_line_c(&a); il_line_m(&b); }
        else if (kind == 1) { il_line_x_c(&a); il_line_x(&b); }
        else if (kind == 2) { il_line_x_c(&a); il_line_b(&b); }
        else { il_line_x_c(&a); il_line_bf(&b); }
        if (words_differ(oA, oB, sizeof oA) || words_differ(&va, &vb, sizeof va)) { ++bad2[kind]; if (bad2[kind] < 4) out_int(-2000000 - trial); }
    }
    out_int(pps); out_int(xfades); out_int(bad2[0]); out_int(bad2[1]); out_int(bad2[2]); out_int(bad2[3]);
    return 0;
}
