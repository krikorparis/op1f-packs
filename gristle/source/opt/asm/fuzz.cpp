// fuzz.cpp (Gristleizer v0.1.5): gz_frames_vca / gz_frames_vcf (gen_bfin.py's assembly) against gz_frames_c on random
// states and loop values, in the GNU Blackfin simulator: the channels' states anywhere in their ranges (C3 up to its
// +/-10 V, the high-pass and DC blocker far out), the gate control from -8 V (the low rows, the FET pinched off) to the
// junction, MIX and DRIVE ramps, every take-back shift, the LFO free and locked from any phase, block lengths 0 .. 64,
// inputs from silence to full scale. Compares the buffers, the whole GzState and the loop's outputs (gate, its step,
// MIX, DRIVE, peak, knee count; v0.1.6: the dry's peak). Prints: trials, trials that differ, the first that differs
// (-1: none); v0.1.6: and gz_take_bfin's trials against gz_take_input_c that differ.
#ifndef TRIALS
#define TRIALS 2000
#endif
#define GZ_ASM 1
#include "gristle_dsp.h"
extern "C" void out_int(int);
static unsigned rng = 12345;
static unsigned rnd() { rng = rng * 1664525u + 1013904223u; return rng; }
static int span(int lo, int hi) { return lo + (int)((rnd() >> 17) * (((unsigned)hi - (unsigned)lo) >> 15)); }   // about uniform, no division
static int pm(int a) { return span(-a, a); }
static int tab(const int* t, int n) { return t[(rnd() >> 12) * (unsigned)n >> 20]; }
static GzState sa, sb;
static int la[64], ra[64], lb[64], rb[64];
int main() {
    int bad = 0, first = -1;
    for (int t = 0; t < TRIALS; ++t) {
        GzState& s = sa;
        int* w = (int*)&s;
        for (unsigned i = 0; i < sizeof s / 4; ++i) w[i] = (int)rnd();
        s.magic = GZ_MAGIC;
        for (int c = 0; c < 2; ++c) {
            GzChan& ch = s.ch[c];
            int sc = (t & 3) == 0 ? 2 : 1;                       // now and then far out
            ch.hp_x1 = pm(1 << 27); ch.hp_y1 = pm((1 << 27) * sc); ch.s3 = pm(10 << 27); ch.s2 = pm(24 << 24);
            ch.dc_x1 = pm((1 << 28) * sc); ch.dc_y1 = pm(1 << 28);
            if ((t & 7) == 1) ch.s3 = ((rnd() >> 16) & 1) ? (10 << 27) - (int)((rnd() >> 16) & 255) : -(10 << 27) + (int)((rnd() >> 16) & 255);
        }
        s.ramp = span(GZ_THR_DN, GZ_THR_UP); s.hi = (int)((rnd() >> 16) & 1); s.tri = pm(8 << 24); s.cy = pm(8 << 24); s.cz = pm(8 << 24);
        s.lfo = pm(8 << 24);
        s.lk_n = (gz_u32)span(1 << 12, 1 << 28); s.lk_rise = (gz_u32)span(1 << 10, (int)s.lk_n); s.lk_ph = (gz_u32)span(0, (int)s.lk_n - 1);
        s.lk_up = span(1 << 10, 1 << 28); s.lk_fall = span(1 << 20, GZ_RESET);
        sb = sa;
        GzLoop a; { int* z = (int*)&a; for (unsigned i = 0; i < sizeof a / 4; ++i) z[i] = 0; }   // v0.1.6: zeroed first (the compiler cannot see every field set)
        int mode = (int)((rnd() >> 16) & 1);
        a.frames = (t & 7) == 3 ? (int)((rnd() >> 10) & 63) : 64;
        if ((t & 63) == 7) a.frames = 0;
        a.locked = ((rnd() >> 16) & 3) == 0;
        a.vgc = (t & 3) == 2 ? span(-(8 << 24), -(7 << 23)) : span(-(6 << 24), GZ_VGJ + (1 << 24)); a.vgc_step = (int)rnd();
        int mix_to = (t & 3) == 0 ? 32768 : span(0, 32768); a.mix = (t & 12) == 0 ? mix_to : span(0, 32768);
        if ((t & 15) == 5) a.mix = 32768;
        a.mix_step = (mix_to - a.mix) >> 6;
        int vfs_to = tab(GZ_DRIVE_VFS15, 101); a.vfs15 = tab(GZ_DRIVE_VFS15, 101); a.vfs_step = (vfs_to - a.vfs15) >> 6;
        int lg = span(-400000, 420000), mant, shift; gz_exp2(lg, &mant, &shift); a.mant = mant; a.shift = shift;
        a.pk = (int)((rnd() >> 16) & 0xffff); a.past = (int)((rnd() >> 16) & 255); a.pkd = (int)((rnd() >> 8) & 0xfffff);
        a.up = ((rnd() >> 16) & 1) ? tab(GZ_SPEED_UP, 1001) : tab(GZ_SPEED_UP_W, 1001);   // v0.1.6: WIDE's rates too
        a.wave = (int)((rnd() >> 16) & 3); a.vshp = ((rnd() >> 16) & 1) ? (int)GZ_SHAPE_EVEN_V : tab(GZ_SHAPE_V, 101);
        a.wv = tab(GZ_DEPTH_WV, 101); a.dec = tab(GZ_DEPTH_DEC, 101); a.dd = tab(GZ_DEPTH_D, 101);
        int b = span(0, 1000); a.vb = GZ_BIAS_V[b]; a.kb4 = 4 * GZ_BIAS_K[b];
        a.mant15 = mant >> 15; a.lim = shift > 0 ? (4 << 24) >> shift : (shift < -31 ? 0 : 0x7fffffff);
        a.nlim = -a.lim; a.sha = gz_clamp(shift, -31, 31); a.one15 = 32768;
        a.k = GZ_ASM_K; a.tanh = GZ_TANH; a.ratio = GZ_RATIO_VCA; a.ratio_lo = GZ_RATIO_VCA_LO; a.softplus = GZ_SOFTPLUS; a.tri = GZ_TRI;
        int amp = (t & 15) == 0 ? 0 : ((t & 15) == 1 ? 0x7fffffff : (int)(rnd() >> 1));
        for (int i = 0; i < 64; ++i) {
            int x = (int)rnd(), y = (int)rnd();
            x = ((x >> 16) * (amp >> 16)) << 1; y = ((y >> 16) * (amp >> 16)) << 1;
            la[i] = lb[i] = x; ra[i] = rb[i] = y;
        }
        GzLoop b1 = a, b2 = a;
        b1.left = la; b1.right = ra; b2.left = lb; b2.right = rb;
        gz_frames_c(&sa, &b1, mode);
        if (mode == GZ_MODE_VCA) gz_frames_vca(&sb, &b2); else gz_frames_vcf(&sb, &b2);
        int d = 0;
        for (int i = 0; i < 64; ++i) if (la[i] != lb[i] || ra[i] != rb[i]) d = 1;
        const int* p = (const int*)&sa; const int* q = (const int*)&sb;
        for (unsigned i = 0; i < sizeof sa / 4; ++i) if (p[i] != q[i]) d = 1;
        if (b1.vgc != b2.vgc || b1.vgc_step != b2.vgc_step || b1.mix != b2.mix || b1.vfs15 != b2.vfs15 || b1.pk != b2.pk || b1.past != b2.past || b1.pkd != b2.pkd) d = 1;
        if (d) {
            ++bad; if (first < 0) first = t;
#ifdef DETAIL
            out_int(0x77770000 | t); out_int(mode); out_int(a.locked); out_int(a.frames); out_int(a.mix); out_int(a.vgc);
            for (int i = 0; i < 64; ++i) if (la[i] != lb[i] || ra[i] != rb[i]) { out_int(0x66660000 | i); out_int(la[i]); out_int(lb[i]); out_int(ra[i]); out_int(rb[i]); break; }
            for (unsigned i = 0; i < sizeof sa / 4; ++i) if (p[i] != q[i]) { out_int(0x55550000 | i); out_int(p[i]); out_int(q[i]); }
            out_int(b1.past); out_int(b2.past); out_int(b1.pk); out_int(b2.pk);
            out_int(0x44440000); out_int(a.mix); out_int(a.mix_step); out_int(a.mant15); out_int(a.shift); out_int(a.lim); out_int(a.vfs15); out_int(a.vfs_step);
#endif
        }
    }
    // v0.1.6: gz_take_bfin against gz_take_input_c: random blocks (full scale, the saturation reached), both modes, 1..64 frames
    int tbad = 0;
    for (int t = 0; t < TRIALS; ++t) {
        static int ext[128];
        int fr = 1 + (int)((rnd() >> 10) & 63), add = (int)((rnd() >> 16) & 1);
        for (int i = 0; i < 64; ++i) { la[i] = lb[i] = (int)rnd(); ra[i] = rb[i] = (int)rnd(); }
        for (int i = 0; i < 128; ++i) ext[i] = (t & 3) == 0 ? (((rnd() >> 16) & 1) ? 0x7fffffff : (int)0x80000000u) : (int)rnd();
        gz_take_input_c(la, ra, ext, (gz_u32)fr, add);
        GzTakeArgs ta; ta.left = lb; ta.right = rb; ta.ext = ext; ta.frames = (gz_u32)fr; ta.add = (gz_u32)add;
        gz_take_bfin(&ta);
        for (int i = 0; i < 64; ++i) if (la[i] != lb[i] || ra[i] != rb[i]) { ++tbad; break; }
    }
    out_int(TRIALS); out_int(bad); out_int(first); out_int(tbad);
    return 0;
}
