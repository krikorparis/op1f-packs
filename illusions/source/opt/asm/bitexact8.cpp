// v0.8 against v0.7: every sample and the voice state, over the 72 cases of opt/bitexact.cpp (FWD, 0 dB) and the
// same with the v0.4 controls (PLAY MODEs, VOLUME cuts and boosts, TUNE), fades (quiet), retriggers, pitch jumps,
// notes whose sample ends (rest) and a second note after a rest. R = v0.7's C, N = v0.8 (its C on x86; on the
// Blackfin simulator, with IL_ASM, the hand-written filter loop).
#ifdef HOST
#include <cstdio>
#include <cstring>
#include <cstdlib>
#define OUT(x) printf("%d\n", (int)(x))
#else
extern "C" void out_int(int);
#define OUT(x) out_int((int)(x))
extern "C" void* memset(void* d, int c, unsigned n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
extern "C" void* memcpy(void* d, const void* s, unsigned n) { unsigned char* p = (unsigned char*)d; const unsigned char* q = (const unsigned char*)s; while (n--) *p++ = *q++; return d; }
#endif
namespace R {
#include "dsp_ref.h"
}
namespace N {
#include "dsp_new.h"
}
#ifndef BLOCKS
#define BLOCKS 700
#endif
static unsigned rng = 12345; static unsigned rnd() { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
static unsigned char mono[60000], st[80000], sq[20000], shortw[3000];
static int oR[256], oN[256];
static const short SINE[64] = {0,98,195,290,382,471,555,634,707,773,831,881,924,957,981,995,1000,995,981,957,924,881,831,773,707,634,555,471,382,290,195,98,0,-98,-195,-290,-382,-471,-555,-634,-707,-773,-831,-881,-924,-957,-981,-995,-1000,-995,-981,-957,-924,-881,-831,-773,-707,-634,-555,-471,-382,-290,-195,-98};
static int sn(int i) { return SINE[i & 63]; }   // sine x 1000, 64 a cycle
static int rr(int m) { return (int)(((rnd() & 0xffffu) * (unsigned)m) >> 16); }   // 0..m-1, no division
static int m6(int x) { while (x >= 6) x -= 6; return x; }
int main() {
    for (int i = 0; i < 60000; ++i) { int env = 1000 - ((i * 937) >> 16); if (env < 50) env = 50; int v = ((sn(i * 3) * 2 + sn(i * 5 + 7)) * env >> 15) + rr(41) - 20; int c = 128 + v; mono[i] = (unsigned char)(c < 1 ? 1 : c > 255 ? 255 : c); }
    for (int i = 0; i < 40000; ++i) { st[2 * i] = (unsigned char)(128 + ((sn(i) * 123) >> 10)); st[2 * i + 1] = (unsigned char)(rr(255) + 1); }
    for (int i = 0, c = 0, h = 0; i < 20000; ++i) { sq[i] = h ? 250 : 6; if (++c == 67) { c = 0; h ^= 1; } }
    for (int i = 0; i < 3000; ++i) shortw[i] = (unsigned char)(128 + ((sn(i * 2) * 102) >> 10));
    int total_cases = 0, bad_cases = 0, sdiff = 0; unsigned diff = 0, total = 0, rests = 0, plain_blocks = 0, mono_blocks = 0;
    const int MODES[6] = {0, 1, 2, 3, 4, 0};
    for (int set = 0; set < 3; ++set)                               // 0: the 72 cases; 1: v0.4 controls; 2: rests
    for (int lay = 0; lay < 4; ++lay) for (int ri = 0; ri < 3; ++ri) for (int mixi = 0; mixi < 3; ++mixi) for (int loop = 0; loop < 2; ++loop) {
        R::IlVoice vr; N::IlVoice vn; memset(&vr, 0, sizeof vr); memset(&vn, 0, sizeof vn);
        R::IlBlock b; memset(&b, 0, sizeof b);
        const unsigned char* d0; unsigned f0, s0 = 0;
        if (set == 2) { d0 = lay == 1 ? shortw : lay == 2 ? sq : mono; f0 = lay == 1 ? 3000 : lay == 2 ? 20000 : lay == 3 ? 0 : 60000; }
        else { d0 = lay == 1 ? st : lay == 2 ? sq : mono; f0 = lay == 1 ? 40000 : lay == 2 ? 20000 : 60000; s0 = lay == 1; }
        b.layer[0].data = d0; b.layer[0].frames = f0; b.layer[0].stereo = s0; b.layer[0].st = lay == 3 && set != 2 ? 99 : 34;
        b.layer[0].play_start = 0; b.layer[0].play_end = f0;
        if (loop && f0) { if (set == 2) { b.layer[0].loop_start = f0 >> 2; b.layer[0].loop_end = f0 >> 1; } else { b.layer[0].loop_start = 1000; b.layer[0].loop_end = 1000 + 2000 + 13 * lay; } }
        b.layer[1] = b.layer[0];
        if (lay == 3 && set != 2) { b.layer[1].data = st; b.layer[1].frames = 40000; b.layer[1].stereo = 1; b.layer[1].st = 50; b.layer[1].play_end = 40000; b.layer[1].loop_start = b.layer[1].loop_end = 0; }
        if (set == 1) {                                             // the v0.4 controls
            const int m0 = MODES[m6(lay * 3 + ri + mixi)], m1 = MODES[m6(lay + ri * 2 + mixi + loop)];
            b.layer[0].mode = m0; b.layer[1].mode = m1;
            if (m0 == 4) b.layer[0].loop_start = b.layer[0].loop_end = 0;
            if (m1 == 4) b.layer[1].loop_start = b.layer[1].loop_end = 0;
            b.layer[0].play_start = 200; b.layer[0].play_end = f0 - 500;
            const int VOLS[6] = {49, 43, 61, 73, 0, 55};
            b.vol[0] = VOLS[m6(lay + ri + loop)]; b.vol[1] = VOLS[m6(mixi + 2 * ri + lay)];
            b.tune[0] = rr(2401) - 1200; b.tune[1] = rr(2401) - 1200;
        } else { b.vol[0] = b.vol[1] = 49; }
        b.res = ri * 20; b.mix = mixi * 50; b.detune = rr(101) - 50; b.track = 2;
        const unsigned step = 21426141u >> (lay & 1); b.step = step;
        const unsigned s0r = R::il_start_of(&b.layer[0]), s1r = R::il_start_of(&b.layer[1]);
        R::il_begin(&vr, 0, s0r, s1r); vr.dir[0] = R::il_dir_of(&b.layer[0]); vr.dir[1] = R::il_dir_of(&b.layer[1]);
        N::il_begin(&vn, 0, s0r, s1r); vn.dir[0] = vr.dir[0]; vn.dir[1] = vr.dir[1];
        int case_bad = 0;
        const int blocks = set == 2 ? BLOCKS * 3 : BLOCKS;
        for (int blk = 0; blk < blocks; ++blk) {
            b.freq = 10 + (((sn(((blk * 209) >> 10) + lay * 10) + 1000) * 89 * 33) >> 16);
            b.quiet = (blk >= BLOCKS * 4 / 7 && blk < BLOCKS * 9 / 14) ? 1 : 0;
            if (set != 2 && blk == BLOCKS * 5 / 7) { R::il_begin(&vr, 0, 300, 10); N::il_begin(&vn, 0, 300, 10); }
            if (set == 2 && blk == BLOCKS * 9 / 5) {                // a second note (after a rest, if one came)
                R::il_begin(&vr, 0, s0r, s1r); N::il_begin(&vn, 0, s0r, s1r); vn.dir[0] = vr.dir[0] = R::il_dir_of(&b.layer[0]); vn.dir[1] = vr.dir[1] = R::il_dir_of(&b.layer[1]); }
            if (blk == BLOCKS * 6 / 7) b.step = step * 3;
            N::IlBlock bn; memset(&bn, 0, sizeof bn);
            memset(&bn, 0, sizeof bn);                              // field by field: v0.10's layer is longer
            bn.step = b.step; bn.freq = b.freq; bn.res = b.res; bn.track = b.track; bn.mix = b.mix; bn.detune = b.detune; bn.quiet = b.quiet;
            for (int l = 0; l < 2; ++l) {
                const R::IlLayer& x = b.layer[l]; N::IlLayer& y = bn.layer[l];
                y.data = x.data; y.frames = x.frames; y.stereo = x.stereo; y.st = x.st; y.loop_start = x.loop_start; y.loop_end = x.loop_end;
                y.play_start = x.play_start; y.play_end = x.play_end; y.mode = x.mode; y.fade = 0; bn.vol[l] = b.vol[l]; bn.tune[l] = b.tune[l];
            }
            const unsigned was = vn.sounding;
            if (vn.sounding && vn.gain == (bn.quiet ? 0 : 32767)) ++mono_blocks;
            R::il_render(&vr, &b, oR, 128); N::il_render(&vn, &bn, oN, 128);
            if (was && !vn.sounding) ++rests;
            for (int k = 0; k < 256; ++k) { ++total; if (oR[k] != oN[k]) { ++diff; case_bad = 1; } }
        }
        { unsigned a[sizeof vr / 4], c[sizeof vr / 4]; memcpy(a, &vr, sizeof a); memcpy(c, &vn, sizeof c); for (unsigned i = 0; i < sizeof vr / 4; ++i) if (a[i] != c[i]) { ++sdiff; case_bad = 1; break; } }
        if (case_bad) { ++bad_cases; OUT(-(set * 1000 + lay * 100 + ri * 10 + mixi * 2 + loop) - 1); }
        ++total_cases;
    }
    OUT(total_cases); OUT(total); OUT(diff); OUT(sdiff); OUT(rests); OUT(mono_blocks);
    return diff != 0 || sdiff != 0;
}
