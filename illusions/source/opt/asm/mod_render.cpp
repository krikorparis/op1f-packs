// mod_render.cpp (v0.18, the Blackfin simulator; from xf_render.cpp): whole renders with oscillator 2 modulating
// oscillator 1, v0.18's C (namespace C) against v0.18 with the hand-written assembly (namespace N, il_line_mod), every
// sample and the voice state. Cases: the four types, amounts 0 / 1 / 37 / 100 (and moved while a note plays), layers a
// decaying chord and a square, FWD / BWD / fwdbwd (PPF) / TRIG on each oscillator, crossfades, VOLUME 0 / +12 / -6 dB,
// RESO 0 / 40, blocks of 128 and of odd sizes (frames cut by the block), a fade out and a held silence, a retrigger.
extern "C" void out_int(int);
extern "C" void* memcpy(void* d, const void* s, unsigned n) { unsigned char* p = (unsigned char*)d; const unsigned char* q = (const unsigned char*)s; while (n--) *p++ = *q++; return d; }
extern "C" void* memset(void* d, int c, unsigned n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
#undef IL_ASM
namespace C {
#include "dsp_new.h"
}
#undef IL_FILT
#undef IL_LINE
#undef IL_LINE_X
#undef IL_LINE_B
#undef IL_LINE_MOD
#undef IL_LINE_BF
#define IL_ASM
namespace N {
#include "dsp_new.h"
}
// the test's own % (no libgcc in the simulator's build; the unit's code has none)
extern "C" unsigned __umodsi3(unsigned a, unsigned b) { unsigned r = 0; for (int i = 31; i >= 0; --i) { r = (r << 1) | ((a >> i) & 1u); if (r >= b) r -= b; } return r; }
extern "C" unsigned __udivsi3(unsigned a, unsigned b) { unsigned q = 0, r = 0; for (int i = 31; i >= 0; --i) { r = (r << 1) | ((a >> i) & 1u); if (r >= b) { r -= b; q |= 1u << i; } } return q; }
extern "C" int __modsi3(int a, int b) { const unsigned m = __umodsi3(a < 0 ? 0u - (unsigned)a : (unsigned)a, b < 0 ? 0u - (unsigned)b : (unsigned)b); return a < 0 ? -(int)m : (int)m; }
static unsigned rng = 99; static unsigned rnd() { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
static unsigned char wav[2][24000];
static int oC[256], oN[256];
static const short SINE[64] = {0,98,195,290,382,471,555,634,707,773,831,881,924,957,981,995,1000,995,981,957,924,881,831,773,707,634,555,471,382,290,195,98,0,-98,-195,-290,-382,-471,-555,-634,-707,-773,-831,-881,-924,-957,-981,-995,-1000,-995,-981,-957,-924,-881,-831,-773,-707,-634,-555,-471,-382,-290,-195,-98};
static int words_differ(const void* a, const void* b, unsigned n) { const int* p = (const int*)a; const int* q = (const int*)b; for (unsigned i = 0; i < n / 4; ++i) if (p[i] != q[i]) return 1; return 0; }
int main() {
    for (int i = 0; i < 24000; ++i) { int env = 1000 - (i >> 5); if (env < 100) env = 100; int v = ((SINE[(i * 3) & 63] * 2 + SINE[(i * 5 + 9) & 63]) * env) >> 15; wav[0][i] = (unsigned char)(128 + v); }
    for (int i = 0, c = 0, h = 0; i < 24000; ++i) { wav[1][i] = h ? 240 : 16; if (++c == 61) { c = 0; h ^= 1; } }
    unsigned total = 0, diff = 0; int sdiff = 0, cases = 0, restarts = 0;
    const int MODES[4] = {0, 4, 2, 1}, VOLS[3] = {49, 61, 43}, AMTS[4] = {100, 37, 1, 0}, SIZES[4] = {128, 37, 128, 101};
    for (int ty = 0; ty < 4; ++ty) for (int ai = 0; ai < 4; ++ai) for (int m0 = 0; m0 < 4; ++m0) for (int m1 = 0; m1 < 4; ++m1) for (int vi = 0; vi < 4; ++vi) {          // vi 3: VOLUME 0 dB on both, no crossfade (the fast loops with FWD / TRIG)
        const int w = (m0 + vi) & 1, ri = (m1 + ai) & 1;
        C::IlVoice vc; N::IlVoice vn; memset(&vc, 0, sizeof vc);
        C::IlBlock b; memset(&b, 0, sizeof b);
        for (int l = 0; l < 2; ++l) {
            C::IlLayer* L = &b.layer[l];
            L->data = wav[(w + l) & 1]; L->frames = 24000; L->st = l ? 41 : 34; L->play_start = 500; L->play_end = 22000;
            L->loop_start = l ? 9000 : 6000; L->loop_end = l ? 9000 + 377 : 6000 + 4100; L->mode = (unsigned)MODES[l ? m1 : m0]; L->fade = (unsigned)(vi < 3 && (vi + l) % 3 == 0 ? 30 : 0);
            if (L->mode == 4) L->loop_start = L->loop_end = 0;       // TRIG: the card clears the loop
            b.vol[l] = vi == 3 ? 49 : VOLS[(vi + l) % 3]; b.tune[l] = l ? 700 : 0;
            { unsigned p = 1; for (unsigned i = 0; i < L->frames; ++i) { const unsigned c = L->data[i], d = c >= 128u ? c - 128u : 128u - c; if (d > p) p = d; } L->nq = 32768u / p > 32767u ? 32767u : 32768u / p; }   // v0.19 (as layer_on)
        }
        b.res = ri * 40; b.mix = 50; b.detune = 9; b.track = 2; b.step = 21426141u; b.mod_type = ty; b.mod_amt = AMTS[ai];
        const unsigned s0 = C::il_start_of(&b.layer[0]), s1 = C::il_start_of(&b.layer[1]);
        C::il_begin(&vc, 0, s0, s1); vc.dir[0] = C::il_dir_of(&b.layer[0]); vc.dir[1] = C::il_dir_of(&b.layer[1]);
        memcpy(&vn, &vc, sizeof vc);
        for (int blk = 0; blk < 120; ++blk) {
            b.freq = 20 + ((blk * 7) & 63); b.quiet = blk >= 60 && blk < 70;
            if (ai == 1) b.mod_amt = (blk * 3) % 101;                // the amount moved while the note plays
            if (blk == 90) { C::il_begin(&vc, 0, s0, s1); N::il_begin(&vn, 0, s0, s1); vn.dir[0] = vc.dir[0] = C::il_dir_of(&b.layer[0]); vn.dir[1] = vc.dir[1] = C::il_dir_of(&b.layer[1]); }
            N::IlBlock bn; memcpy(&bn, &b, sizeof bn);
            const int n = SIZES[(blk + ty) & 3];
            const unsigned i0 = vc.idx[0];
            C::il_render(&vc, &b, oC, n); N::il_render(&vn, &bn, oN, n);
            if (ty == 3 && vc.idx[0] < i0 && m0 <= 1) ++restarts;
            for (int k = 0; k < 2 * n; ++k) { ++total; if (oC[k] != oN[k]) ++diff; }
        }
        if (words_differ(&vc, &vn, sizeof vc)) ++sdiff;
        ++cases;
    }
    out_int(cases); out_int((int)total); out_int((int)diff); out_int(sdiff); out_int(restarts);
    return 0;
}
