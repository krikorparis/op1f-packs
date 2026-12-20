// gristle_dsp.h: the Gristleizer's sound in fixed point, for the OP-1 field's audio thread. Stereo: one LFO, two
// audio paths (two FETs, the right one pinching off 0.09 V lower, as two parts from one bag).
//
// The circuit is described stage by stage in ref/gz_ref.h; this file follows the reference model (ref/gz_ref.c) step
// for step, and ref/test_dsp.cpp checks it against it. Where it differs:
//   - node X in VCA mode: interpolated tables of Vx / Vth (gristle_tables.h, solved by the reference's Newton) instead
//     of a Newton solve each sample;
//   - v0.1.2: while IC2B is held at a rail (VCF), node X is not solved again (the reference does): the linear step
//     stands;
//   - node X in VCF mode (op amp in its linear range): the FET's current is evaluated once at the prediction without
//     it (it changes node X by at most 6 %), instead of a Newton solve;
//   - the take-back of the gain is smoothed from block to block (20 ms);
//   - v0.1.6: the level cap (not in the pedal): the wet held at most 9 dB over the dry (gz_cap_after);
//   - v0.1.4: SHAPE is fixed where the triangle rises half its cycle (GZ_SHAPE_EVEN_V); and the LFO may be locked to
//     the unit's tempo (GzClock): its ramp is then set from a phase that follows the clock (gz_lock_ramp) instead of
//     being integrated, and IC3C, C7 and the control network after it run as before.
//
// Units: volts in Q24 (16777216 = 1 V); coefficients in Q30; ratios in Q15; gains in log2 Q16. No float, no division
// other than by a power of two, no 64-bit product (products go through 16-bit halves), no memcpy.
#ifndef GRISTLE_DSP_H
#define GRISTLE_DSP_H

#include "gristle_tables.h"

typedef unsigned int gz_u32;

enum { GZ_FRAMES = 64, GZ_MAGIC = 0x47523031 };     // "GR01"
enum { GZ_WAVE_RISE = 0, GZ_WAVE_FALL = 1, GZ_WAVE_TRI = 2, GZ_WAVE_SQUARE = 3, GZ_MODE_VCA = 0, GZ_MODE_VCF = 1 };

struct GzChan {
    int hp_x1, hp_y1;          // C1/R1
    int s3, s2;                // the band-pass's capacitor histories, volts (S = s / G)
    int dc_x1, dc_y1;          // output DC blocker
};

struct GzState {
    gz_u32 magic;
    GzChan ch[2];
    int ramp, hi;              // IC3A's output (volts, Q28); IC3D's output high (1) or low (0)
    int tri;                   // IC3C's output in the triangle position (C7)
    int cy, cz;                // the control network: C4 and C5
    int lfo;                   // what drove the DEPTH pot at the end of the last block (the page)
    int led;                   // Q3's LED, at the end of the last block
    int vg;                    // the gate control at the end of the last block (the page; the next block starts from it)
    int out_lg;                // the take-back as last used, log2 Q16 (smoothed)
    int mix;                   // MIX at the end of the last block, Q15
    int vfs;                   // v0.1.3: DRIVE's input scale at the end of the last block, Q15 (ramped as MIX)
    int peak;                  // the wet stage's peak in the last block, Q15 of full scale (the page's lightning)
    int clip;                  // samples in the last block where an op amp of the audio path was past its knee
    // v0.1.4: the clock lock (0 while the LFO runs free)
    int lk_on;                 // locked in the last block
    gz_u32 lk_ph;              // the phase: samples since the cycle began (the ramp at its lowest), Q8
    gz_u32 lk_n, lk_rise;      // the cycle and its rising part, samples Q8
    int lk_up, lk_fall;        // the ramp's rise and fall a sample (Q28), as IC3A's would be at that rate
    gz_u32 lk_period;          // the clock's period the cycle was worked out for (a 96th of a beat, samples x 2^18)
    int lk_key;                // the division, group and clamp it was worked out for
    int lk_div;                // the division that plays (the one asked, or slower where the LFO cannot reach it)
    int lk_speed;              // the SPEED (0..8000) whose rate is nearest: the take-back's
    int lk_play;               // v0.1.7: no longer read or written (START gone); kept, the state's layout is the assembly's
    gz_u32 lk_notes;           // the notes begun, as last seen
    // v0.1.6: the level cap (Krikor 2026-12-20): followers of the blocks' peaks (Q24 of full scale), and the cap
    int cap_d, cap_w;          // the dry's, and the wet's without the cap
    int cap_lg;                // the cap applied (log2 Q16, 0 or below): added to the take-back
};

// The values, in the effect's own numbers: speed 0..8000 (v0.1.1: eighths of v0.1's 0..1000 steps, interpolated), depth
// 0..1000, bias 0..1000, mix 0..1000, wave 0..3, mode 0/1, shape 0..100, drive 0..1000. v0.1.3 (Krikor: no steps on an
// analog machine): depth, mix and drive 0..1000 (were 0..100); the tables of 101 entries are read between their entries.
// v0.1.4: shape GZ_SHAPE_FIXED (the pack's) is the fixed trimmer below; 0..100 is still read (the tests, the tools).
// v0.1.6: wide 1: SPEED's WIDE range (Krikor 2026-12-20, shift + blue click): our law with IC3A's current x 2.56, 0.04 ..
// 99 Hz (the V3 Tabletop's top); 0: NORMAL, 0.01 .. 39 Hz as before. Last, so that older initialisers read NORMAL.
struct GzValues { int speed, depth, bias, mix, wave, mode, shape, drive, wide; };
enum { GZ_SHAPE_START = 53, GZ_DRIVE_START = 500, GZ_SHAPE_FIXED = -1 };
// v0.1.4 (Krikor 2026-12-15: no SHAPE knob; fixed where rise and fall are 50 % each): the trimmer's share of Q2's base
// where the pack's triangle rises for 50.000 % of its cycle at 0.81 Hz (test/shape_even.cpp; 86.26 on the old 0..100
// scale). C7's lag shifts it at fast rates: 49.9 % at 3.5 Hz, 49.1 % at 25 Hz, 48.6 % at 39 Hz. The step at each
// reset (Q2: 0.42 V/V one side, 0.75 V/V the other) stays: 5.3 V.
enum { GZ_SHAPE_EVEN_V = 19491930 };
static inline int gz_shape_v(int shape) { return shape < 0 ? (int)GZ_SHAPE_EVEN_V : GZ_SHAPE_V[shape > 100 ? 100 : shape]; }
// For tools written with v0.1.2's numbers (depth, mix, drive 0..100): the same values in v0.1.3's.
static inline GzValues gz_from_v012(const GzValues* v) { GzValues f = *v; f.depth *= 10; f.mix *= 10; f.drive *= 10; return f; }
// 0..1000 as a position in a 101-entry table, 1/256 steps (x 25.6, rounded, no division)
static inline int gz_pos1000(int v) { return (v * 13107 + 256) >> 9; }
// 0..1000 as Q15 (x 32.768, no division)
static inline int gz_q15_1000(int v) { return (v * 1073742) >> 15; }

static inline int gz_clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

// v0.1.4: floor((n x 2^sh) / d) for 0 < d < 2^31, the quotient under 2^32, by shifts and subtractions (the Blackfin has
// no divide, and no pack offers libgcc's). 32 + sh rounds; the clock's few a block.
static inline gz_u32 gz_udiv(gz_u32 n, gz_u32 d, int sh) {
    gz_u32 q = 0, r = 0;
    for (int i = 31 + sh; i >= 0; --i) {
        r = (r << 1) | (i >= sh ? (n >> (i - sh)) & 1u : 0u);
        q <<= 1;
        if (r >= d) { r -= d; q |= 1u; }
    }
    return q;
}
static inline gz_u32 gz_umod(gz_u32 n, gz_u32 d) { return n - gz_udiv(n, d, 0) * d; }

// A 1001-entry SPEED table at speed 0..8000 (eighths of its steps), linear in between (v0.1.1, as v0.2).
enum { GZ_SPEED_TOP = 8000 };
// v0.1.6: the range's tables (NORMAL / WIDE)
static inline const int* gz_up_tab(int wide) { return wide ? GZ_SPEED_UP_W : GZ_SPEED_UP; }
static inline const int* gz_ac_tab(int wide) { return wide ? GZ_SPEED_AC_W : GZ_SPEED_AC; }
static inline int gz_speed_tab(const int* t, int speed) {
    int s = gz_clamp(speed, 0, GZ_SPEED_TOP), i = s >> 3, f = s & 7;
    if (i >= 1000) return t[1000];
    int d = t[i + 1] - t[i];
    return t[i] + (d >> 3) * f + (((d & 7) * f) >> 3);
}

// a x c / 2^30, |a| < 2^30, |c| < 2^30: four 16-bit products, truncated (error under 4 LSB).
static inline int gz_mul30(int a, int c) {
    int ah = a >> 16, ch = c >> 16;
    int al = a & 0xffff, cl = c & 0xffff;
    return ah * ch * 4 + ((ah * cl) >> 14) + ((al * ch) >> 14) + (int)(((gz_u32)al * (gz_u32)cl) >> 30);
}

// a x b / 2^24 (volts x volts), |a|, |b| < 2^28 and the result under 128.
static inline int gz_mul24(int a, int b) {
    int ah = a >> 16, bh = b >> 16;
    int al = a & 0xffff, bl = b & 0xffff;
    return ah * bh * 256 + ((ah * bl) >> 8) + ((al * bh) >> 8) + (int)(((gz_u32)al * (gz_u32)bl) >> 24);
}

// x x r / 2^15, r a ratio 0..32768 (|x| < 2^30): two products.
static inline int gz_mulq15(int x, int r) { return (x >> 15) * r + (((x & 0x7fff) * r) >> 15); }

// x x c / 2^(15 + sh): a small coefficient c (Q15) kept at 15 bits by a shift.
static inline int gz_mulqs(int x, int c, int sh) { return gz_mulq15(x, c) >> sh; }

// d (Q24, d >= 0) through k x tanh(d / k) for a knee k = 2^24 >> kshift (kshift 2: 0.25, 3: 0.125).
static inline int gz_knee(int d, int kshift) {
    if (d >= ((4 << 24) >> kshift)) return GZ_TANH[256] >> kshift;   // past 4 knees (and no overflow below)
    int u = d << kshift;                         // d / k in Q24
    int i = u >> 18, f = (u >> 10) & 255;        // u x 64: the table's step
    int t0 = GZ_TANH[i], t1 = GZ_TANH[i + 1];
    return (t0 + (((t1 - t0) >> 8) * f)) >> kshift;
}

// An op amp's output: linear, then rounded into its rails over the last 0.25 V.
static inline int gz_sat(int x, int hi, int lo, int* past) {
    if (x > hi - GZ_KNEE) { ++*past; return hi - GZ_KNEE + gz_knee(x - (hi - GZ_KNEE), 2); }
    if (x < lo + GZ_KNEE) { ++*past; return lo + GZ_KNEE - gz_knee((lo + GZ_KNEE) - x, 2); }
    return x;
}

// The FET's drain current times 1/g_lin, in VCF mode, at node X = vx (Q27), the gate control vgc (Q24): volts, Q27.
// *slope: its slope against vx (dimensionless, Q24), for one Newton step without a division. Lambda is left out here
// (under 0.2 % with the millivolts across the channel in this mode).
static inline int gz_fet(int vx, int vgc, int* slope) {
    int vx24 = vx >> 3;
    int vg = vgc, follows = 0;
    if (vg > GZ_VGJ) vg = GZ_VGJ;                // gate-source junction
    if (vg > vx24 + GZ_VGJ) { vg = vx24 + GZ_VGJ; follows = 1; }   // gate-drain junction
    int vgs, vds, neg;
    if (vx >= 0) { vgs = vg; vds = vx; neg = 0; } else { vgs = vg - vx24; vds = -vx; neg = 1; }
    int vds24 = vds >> 3;
    int vov = vgs - GZ_VTO;
    *slope = 0;
    if (vov <= -(1 << 23)) return 0;             // pinched off
    if (vov < (1 << 23)) {                       // the soft edge, -0.5 .. +0.5 V
        int u = vov + (1 << 23);
        int i = u >> 17, f = (u >> 9) & 255;
        vov = GZ_SOFTPLUS[i] + (((GZ_SOFTPLUS[i + 1] - GZ_SOFTPLUS[i]) * f) >> 8);
    }
    int e, t = gz_mulqs(gz_clamp(vds24, 0, 12 << 24), GZ_AD_BETA22, 7);   // beta/g x Vds
    if (vds24 < vov) {                           // triode: beta Vds (2 Vov - Vds)
        int g = gz_mulqs(2 * vov - vds24, GZ_AD_BETA22, 7);
        e = vds < (1 << 27) ? gz_mulq15(vds, g >> 9) : gz_mulq15(gz_clamp(vds24, 0, 12 << 24), g >> 9) * 8;
        *slope = neg && !follows ? g + t : g - t;
    } else {                                     // saturation: beta Vov^2
        e = gz_mulqs(gz_mul24(vov, vov), GZ_AD_BETA22, 7) * 8;
        *slope = neg && !follows ? 2 * gz_mulqs(vov, GZ_AD_BETA22, 7) : 0;
    }
    return neg ? -e : e;
}

// Vx / Vth from a [gate][vth] table, bilinear. Gate rows: 2^rows_log2 a volt from -3.5 V; below -3.5 V (v0.1.2: the gate
// reaches about -5.5 V) the `tlo` table's rows, 1/8 V from -6 V. Columns: 1/8 V from -9 V;
// or, with `fine` (the VCA's), 1/32 V between -1 and +1 V.
static inline int gz_ratio(const short* t, int vth, int vgc, int rows_log2, int fine, const short* tlo) {
    int a = gz_clamp(vth + (9 << 24), 0, (18 << 24) - 1), i, fi, nv = GZ_NV;
    if (fine) {
        nv = GZ_NV_VCA;
        if (a < (8 << 24)) { i = a >> 21; fi = (a >> 13) & 255; }
        else if (a < (10 << 24)) { int c = a - (8 << 24); i = 64 + (c >> 19); fi = (c >> 11) & 255; }
        else { int c = a - (10 << 24); i = 128 + (c >> 21); fi = (c >> 13) & 255; }
    } else { i = a >> 21; fi = (a >> 13) & 255; }
    if (vgc < -(7 << 23)) {                       // below -3.5 V: 1/8 V rows from -6 V
        int bl = gz_clamp(vgc + (6 << 24), 0, (5 << 23) - 1);
        t = tlo; rows_log2 = 3;
        int g = bl >> 21, fg = (bl >> 13) & 255;
        const short* r0 = t + g * nv + i;
        const short* r1 = r0 + nv;
        int x0 = r0[0] + (((r0[1] - r0[0]) * fi) >> 8);
        int x1 = r1[0] + (((r1[1] - r1[0]) * fi) >> 8);
        return x0 + (((x1 - x0) * fg) >> 8);
    }
    int b = gz_clamp(vgc + (7 << 23), 0, (4 << 24) - 1);
    int g = b >> (24 - rows_log2), fg = (b >> (16 - rows_log2)) & 255;
    const short* r0 = t + g * nv + i;
    const short* r1 = r0 + nv;
    int x0 = r0[0] + (((r0[1] - r0[0]) * fi) >> 8);
    int x1 = r1[0] + (((r1[1] - r1[0]) * fi) >> 8);
    return x0 + (((x1 - x0) * fg) >> 8);
}

// 2^(lg / 65536) as a mantissa (Q30, 0.5 .. 1) and a shift.
static inline void gz_exp2(int lg, int* mant, int* shift) {
    int n = lg >> 16;                            // floor
    int f = lg & 0xffff, i = f >> 8, fr = f & 255;
    *mant = GZ_EXP2[i] + (((GZ_EXP2[i + 1] - GZ_EXP2[i]) >> 8) * fr);
    *shift = n + 1;                              // the table holds 2^x / 2
}

static inline int gz_table1(const int* t, int n, int pos_q8) {   // a 1-D table at a position in 1/256 steps
    if (pos_q8 <= 0) return t[0];
    if (pos_q8 >= (n - 1) << 8) return t[n - 1];
    int i = pos_q8 >> 8, f = pos_q8 & 255;
    int d = t[i + 1] - t[i];                     // split: d x f may pass 2^31
    return t[i] + (d >> 8) * f + (((d & 255) * f) >> 8);
}

// The VCA's take-back (log2 Q16) for these values: the gain at the lowest gate the LFO reaches.
// v0.1.4: at `speed` (the knob's, or the locked rate's nearest).
static inline int gz_back_lg(const GzValues* v, int speed) {
    int w = gz_clamp(v->wave, 0, 3), b = gz_clamp(v->bias, 0, 1000);
    int low = GZ_LFO_MEAN[w] + gz_mul30(GZ_LFO_MIN[w] - GZ_LFO_MEAN[w], gz_speed_tab(gz_ac_tab(v->wide), speed));
    int vw = gz_mul30(low, gz_table1(GZ_DEPTH_D, 101, gz_pos1000(gz_clamp(v->depth, 0, 1000))));
    int vg = GZ_BIAS_DC[b] + gz_mul30(vw, GZ_BIAS_WD[b]) + GZ_VD1;
    int pos = gz_clamp(vg + (6 << 24), 0, 13 << 23) >> 11;      // 1/32 V steps from -6 V, Q8
    int dpos = (gz_clamp(v->drive, 0, 1000) * 20972 + 2048) >> 12;  // DRIVE / 50, Q8
    int r = dpos >> 8, fr = dpos & 255;
    if (r >= 20) { r = 19; fr = 256; }
    int b0 = gz_table1(GZ_BACK_LG + r * 209, 209, pos), b1 = gz_table1(GZ_BACK_LG + (r + 1) * 209, 209, pos);
    return b0 + (((b1 - b0) * fr) >> 8);
}

static inline int gz_out_lg_at(const GzValues* v, int speed) {
    int d = gz_pos1000(gz_clamp(v->drive, 0, 1000));
    if (v->mode == GZ_MODE_VCF) return gz_table1(GZ_OUT_LG_VCF, 101, d);
    return gz_table1(GZ_OUT_LG_VCA, 101, d) + gz_back_lg(v, speed);
}
static inline int gz_out_lg(const GzValues* v) { return gz_out_lg_at(v, v->speed); }

static inline void gz_start(GzState* s, const GzValues* v) {
    s->magic = GZ_MAGIC;
    for (int c = 0; c < 2; ++c) {
        GzChan* ch = &s->ch[c];
        ch->hp_x1 = ch->hp_y1 = ch->s3 = ch->s2 = ch->dc_x1 = ch->dc_y1 = 0;
    }
    s->ramp = 0; s->hi = 0; s->tri = 0; s->cy = 0; s->cz = 0; s->lfo = 0; s->led = 0; s->vg = GZ_VD1;
    s->out_lg = gz_out_lg(v);
    s->mix = gz_q15_1000(gz_clamp(v->mix, 0, 1000));
    s->vfs = gz_table1(GZ_DRIVE_VFS15, 101, gz_pos1000(gz_clamp(v->drive, 0, 1000)));
    s->peak = 0; s->clip = 0;
    s->lk_on = 0; s->lk_ph = 0; s->lk_n = 0; s->lk_rise = 0; s->lk_up = 0; s->lk_fall = 0; s->lk_period = 0; s->lk_key = -1;
    s->lk_div = -1; s->lk_speed = 0; s->lk_play = 0; s->lk_notes = 0;
    s->cap_d = s->cap_w = 0; s->cap_lg = 0;
}

// v0.1.6: log2(x) in Q16 for x >= 1 (0 for 0): the top bit's place by halves, then GZ_LOG2 between its entries.
static inline int gz_log2q16(gz_u32 x) {
    if (!x) return 0;
    int e = 16;
    if (x >= (1u << 16)) { x >>= 8; e += 8; if (x >= (1u << 16)) { x >>= 8; e += 8; } }
    else { if (x < (1u << 8)) { x <<= 8; e -= 8; } }
    if (x >= (1u << 16)) { x >>= 4; e += 4; } else if (x < (1u << 12)) { x <<= 4; e -= 4; }
    if (x >= (1u << 16)) { x >>= 2; e += 2; } else if (x < (1u << 14)) { x <<= 2; e -= 2; }
    if (x >= (1u << 16)) { x >>= 1; e += 1; } else if (x < (1u << 15)) { x <<= 1; e -= 1; }
    if (x >= (1u << 16)) { x >>= 1; e += 1; }
    // x in 2^15 .. 2^16 - 1: x / 2^15 = 1 + m / 2^15, e the whole part
    int m = (int)x - 32768, i = m >> 7, f = m & 127;
    return ((e - 1) << 16) + GZ_LOG2[i] + (((GZ_LOG2[i + 1] - GZ_LOG2[i]) * f) >> 7);
}

// v0.1.6 (Krikor 2026-12-20: the effect must never bring very high levels): after a block, its dry peak `pkd` and its
// wet peak `pkw` (Q24 of full scale; the wet after the take-back and the cap, the cap's gain taken off again) move two
// followers (attack 10 ms, release 200 ms, a block at a time) and set the cap for the next block: the wet's follower at
// most GZ_CAP_LG over the dry's, the gain only ever down. While the dry's follower is below -60 dBFS the cap stays.
static inline void gz_cap_after(GzState* s, int pkd, int pkw) {
    int unc = pkw;
    if (s->cap_lg < 0) {                                           // the wet as it would be without the cap
        int mant, shift;
        gz_exp2(-s->cap_lg, &mant, &shift);                        // shift >= 1
        int m = gz_mulq15(pkw, mant >> 15);
        unc = shift >= 6 || m > ((1 << 30) >> shift) ? (1 << 30) : m << shift;
    }
    s->cap_d += gz_mulq15(pkd - s->cap_d, pkd > s->cap_d ? GZ_CAP_ATT15 : GZ_CAP_REL15);
    s->cap_w += gz_mulq15(unc - s->cap_w, unc > s->cap_w ? GZ_CAP_ATT15 : GZ_CAP_REL15);
    if (s->cap_d < GZ_CAP_FLOOR) return;
    int over = gz_log2q16((gz_u32)s->cap_w) - gz_log2q16((gz_u32)s->cap_d) - GZ_CAP_LG;
    s->cap_lg = over > 0 ? -over : 0;
}

// The output soft clipper (not in the pedal), Q24 of full scale: linear to 0.875, then a tanh knee of 0.125.
static inline int gz_out_clip(int y) {
    const int k = 14680064;                      // 0.875
    if (y > k) return k + gz_knee(y - k, 3);
    if (y < -k) return -k - gz_knee(-k - y, 3);
    return y;
}

// The LFO and the control network, one step of 4 samples (the control network smooths at 33 Hz and IC3D's reset
// takes 11 samples: a step of 4 keeps both): returns the gate control (Q24) at the step's end.
static inline int gz_lfo_after(GzState* s, int wave, int vshp, int wv, int dec, int dd, int vb, int kb4);
static inline int gz_lfo_step(GzState* s, int up, int wave, int vshp, int wv, int dec, int dd, int vb, int kb4) {
    // IC3A and IC3D, sample-exact: where the ramp crosses a threshold within the step, it stops there (as the
    // reference's, a sample at a time) and the step's remaining samples go the other way
    int ramp = s->ramp;
    if (!s->hi) {
        int gap = GZ_THR_UP - ramp;
        if (ramp + 4 * up > GZ_THR_UP) {
            int j = 1 + (gap >= up) + (gap >= 2 * up) + (gap >= 3 * up);
            ramp = GZ_THR_UP + (4 - j) * (up - GZ_RESET); s->hi = 1;
        } else ramp += 4 * up;
    } else {
        int fall = GZ_RESET - up, gap = ramp - GZ_THR_DN;
        if (ramp - 4 * fall < GZ_THR_DN) {
            int j = 1 + (gap >= fall) + (gap >= 2 * fall) + (gap >= 3 * fall);
            ramp = GZ_THR_DN + (4 - j) * up; s->hi = 0;
        } else ramp -= 4 * fall;
    }
    s->ramp = ramp;
    return gz_lfo_after(s, wave, vshp, wv, dec, dd, vb, kb4);
}

// v0.1.4: the ramp set from the clock's phase, one step of 4 samples on: rising at lk_up from the lowest threshold for
// lk_rise, then falling at lk_fall (D2/R11's reset) to it, so that a cycle lasts exactly lk_n.
static inline int gz_lock_step(GzState* s, int wave, int vshp, int wv, int dec, int dd, int vb, int kb4) {
    gz_u32 ph = s->lk_ph + (4u << 8);
    if (ph >= s->lk_n) ph -= s->lk_n;
    s->lk_ph = ph;
    const gz_u32 span = (gz_u32)(GZ_THR_UP - GZ_THR_DN);
    if (ph < s->lk_rise) {
        gz_u32 a = (gz_u32)s->lk_up * (ph >> 8) + (((gz_u32)s->lk_up * (ph & 255u)) >> 8);
        s->ramp = a >= span ? GZ_THR_UP : GZ_THR_DN + (int)a;
        s->hi = 0;
    } else {
        gz_u32 t = ph - s->lk_rise, f = (gz_u32)s->lk_fall;
        gz_u32 a = f * (t >> 8) + (f >> 8) * (t & 255u);          // t under 16 samples: f x 15 under 2^32
        s->ramp = a >= span ? GZ_THR_DN : GZ_THR_UP - (int)a;
        s->hi = 1;
    }
    return gz_lfo_after(s, wave, vshp, wv, dec, dd, vb, kb4);
}

// Q2, C7 (IC3C) and the control network, after the ramp: the gate control (Q24) at the step's end.
static inline int gz_lfo_after(GzState* s, int wave, int vshp, int wv, int dec, int dd, int vb, int kb4) {
    int ramp = s->ramp >> 4;                                       // Q24 from here
    // the triangle's C7 always follows (the ramp drives Q2 in every position)
    int vth = gz_mul30(ramp, GZ_RAMP_TO_Q2) + vshp;
    int pos = gz_clamp(vth + (7 << 24), 0, 14 << 24) >> 11;      // 1/32 V, Q8
    int target = gz_table1(GZ_TRI, 449, pos);
    int dummy = 0;
    s->tri = gz_sat(target + gz_mul30(s->tri - target, GZ_A_TRI), GZ_TL_HI, GZ_TL_LO, &dummy);
    int w;
    if (wave == GZ_WAVE_RISE) w = ramp;
    else if (wave == GZ_WAVE_FALL) w = -ramp;
    else if (wave == GZ_WAVE_TRI) w = s->tri;
    else w = ramp < 0 ? GZ_SQ_HI : GZ_SQ_LO;
    int vw = gz_mul30((w >> 1) + (s->lfo >> 1), dd);           // the wave's mean over the step
    s->lfo = w;
    int cy = s->cy, cz = s->cz;
    // C4 (the fast node, 0.24 ms): exact over the step for a held input; C5 (4.8 ms): Euler, with C4 at mid-step
    int aim = cz + gz_mul30(vw - cz, wv);
    int ny = aim + gz_mul30(cy - aim, dec);
    int my = (cy + ny) >> 1;
    s->cy = ny;
    s->cz = cz + gz_mul30(my - cz, 4 * GZ_K_C5R6) + gz_mul30(vb - cz, kb4) + 4 * GZ_K_I5;
    return s->cz + GZ_VD1;
}

// One side's audio pass for one sample: x (volts at the input, Q24) -> the wet output (volts, IC2B's, polarity
// restored), the DC blocker included.
static inline int gz_audio(GzChan* ch, int vin, int vgc, int mode, int* past) {
    int dx = vin - ch->hp_x1, y1 = ch->hp_y1;                     // a dx + b y1, with a and b close to 1
    int vh = dx + y1 - gz_mulqs(dx, GZ_HP_EA, 8) - gz_mulqs(y1, GZ_HP_EB, 7);
    ch->hp_x1 = vin; ch->hp_y1 = vh;
    int vp = gz_sat(gz_clamp(vh, -(4 << 24), 4 << 24) * 11, GZ_R4558_HI, GZ_R4558_LO, past);
    int o;
    if (mode == GZ_MODE_VCA) {
        int vth = gz_mulq15(vp, GZ_VCA_DIV15);
        // node X: the table's ratio (v0.1.5: gz_node's Newton steps, never taken since v0.1, removed with gz_fet_newton)
        int vx = gz_mulq15(vth, gz_ratio(GZ_RATIO_VCA, vth, vgc, GZ_VCA_ROWS == 64 ? 6 : 5, 1, GZ_RATIO_VCA_LO));
        o = gz_sat(-10 * vx, GZ_R4558_HI, GZ_R4558_LO, past);  // |vx| <= |vth| (the ratio is at most 1)
    } else {
        // the multiple-feedback band-pass, trapezoidal: s3 (C3's history, volts, Q27), s2 (C2's, Q24)
        int s3 = ch->s3, s2 = ch->s2;
        int dl = gz_mulqs(vp, GZ_A0_22, 7) - gz_mulqs(s3, GZ_B3_22, 7) + gz_mulqs(s2, GZ_B2_19, 4);   // D = Vx - S3 without the FET
        int slope, e = gz_fet(s3 + dl, vgc, &slope);              // the FET at that prediction, and one Newton step:
        int d = dl - e + gz_mulq15(e, gz_clamp(slope, 0, 1 << 23) >> 9);   // D = Dl - E / (1 + slope) ~ Dl - E (1 - slope)
        d = gz_clamp(d, -(1 << 25), 1 << 25);                      // +/-0.25 V: |O| up to 9 V, held below
        int oi = -(d * GZ_K_INT + gz_mulq15(d, GZ_K_FRAC15));
        o = gz_sat(oi, GZ_R4558_HI, GZ_R4558_LO, past);
        // v0.1.2 (item c, Krikor 2026-12-15): node X is not solved again while IC2B is held at a rail; the loop's
        // linear step stands (the A/B renders differ by -5..-17 dB on hot VCF, judged trivial by ear).
        int v3 = s3 + d, v2 = ((s3 + d) >> 3) - o;
        // v0.1.2: C3 reaches about 8.8 V while IC2B is held at hot DRIVE (v0.1.1 clamped it at 4 V: the held stretches
        // ended early). +/-10 V; the history as 2 (v3 - s3 / 2) so that nothing passes Q27's 16 V.
        v3 = gz_clamp(v3, -(10 << 27), 10 << 27);
        ch->s3 = 2 * gz_clamp(v3 - (s3 >> 1), -(5 << 27), 5 << 27);
        ch->s2 = gz_clamp(2 * v2 - s2, -(24 << 24), 24 << 24);
    }
    int wet = -o;
    int yd = wet - ch->dc_x1 + ch->dc_y1 - gz_mulqs(ch->dc_y1, GZ_DC_E, 10);
    ch->dc_x1 = wet; ch->dc_y1 = yd;
    return yd;
}

// wet volts (Q24) x 2^(lg) -> full scale Q24, held within +/-4 full scale
static inline int gz_scale(int y, int mant, int shift) {
    int m = gz_mulq15(gz_clamp(y, -(1 << 29), 1 << 29), mant >> 15);
    if (shift > 0) {
        int lim = (4 << 24) >> shift;
        m = gz_clamp(m, -lim, lim) * (1 << shift);
    } else if (shift < 0) {
        m = shift < -31 ? 0 : m >> (-shift);
    }
    return gz_clamp(m, -(4 << 24), 4 << 24);
}

// ---------------------------------------------------------------- v0.1.4: the LFO locked to the unit's tempo
// (Krikor 2026-12-15). A click of the blue knob locks it; SPEED's steps are then divisions, slow to fast: 1 bar (4 beats),
// 1/2, 1/4, 1/8, 1/16, 1/32, 1/64; each in three groups, normal, dotted (x 3/2) and triplet (x 2/3). A division the LFO
// cannot reach (faster than its 39 Hz; v0.1.6: 99 Hz in WIDE) plays the next slower one of its group. The phase runs free, or is set back to
// the cycle's start (the ramp at its lowest) at each note begun (NOTE). v0.1.7 (Krikor 2026-12-20): only FREE and NOTE;
// START (1, the tape's start) and BARS (2, the tape's grid) are gone and a sound saved with them reads FREE. The stored
// value keeps its range 0..3 (more values are raw), so that a sound saved with NOTE (3) keeps it.
enum { GZ_DIVS = 7, GZ_GROUPS = 3, GZ_PHASES = 4,
       GZ_GROUP_NORMAL = 0, GZ_GROUP_DOTTED = 1, GZ_GROUP_TRIPLET = 2,
       GZ_PHASE_FREE = 0, GZ_PHASE_NOTE = 3, GZ_DIV_START = 2 };   // 1, 2: v0.1.4 .. v0.1.6's START, BARS, now FREE
// What the card hands the sound about the clock, once a block.
//   lock      1: locked; div 0..6 (1 bar .. 1/64), group, phase as above
//   period    the effect block's: a 96th of a beat in samples x 2^18; 0: no tempo (the LFO then runs free)
//   playing   the tape plays (v0.1.7: not read by the sound; kept for the harnesses' cases)
//   notes     a count of the notes begun on this place's instrument (NOTE: a change sets the phase back)
// (v0.1.7: tape_ok and tape_place, BARS's, are gone.)
struct GzClock { int lock, div, group, phase; gz_u32 period; int playing; gz_u32 notes; };

// A cycle of `n` samples (Q8): the ramp's rise a sample, and the rising part's length (Q8), as IC3A would make it: the
// ramp rises over the span at `up` and falls back at GZ_RESET - up. Two corrections from the rise alone.
static inline void gz_lock_cycle(gz_u32 n, int* up_out, gz_u32* rise_out) {
    const gz_u32 span = (gz_u32)(GZ_THR_UP - GZ_THR_DN);
    gz_u32 up = gz_udiv(span, n, 8), tr = 0;
    for (int it = 0; it < 2; ++it) {
        tr = gz_udiv(span, (gz_u32)GZ_RESET - up, 8);
        up = gz_udiv(span, n - tr, 8);
    }
    *up_out = (int)(up ? up : 1u);
    *rise_out = n - tr;
}
// The cycle (samples, Q8) at the LFO's top rate (SPEED 8000; v0.1.6: of the range): no locked division may be shorter.
static inline gz_u32 gz_lock_shortest(int wide) {
    const gz_u32 span = (gz_u32)(GZ_THR_UP - GZ_THR_DN);
    gz_u32 up = (gz_u32)gz_up_tab(wide)[1000];
    return gz_udiv(span, up, 8) + gz_udiv(span, (gz_u32)GZ_RESET - up, 8);
}
// A division's cycle (samples, Q8) at `period`: a beat is (period x 3) >> 13 samples, a bar four of them.
static inline gz_u32 gz_lock_len(gz_u32 period, int div, int group) {
    if (period > 1400000000u) period = 1400000000u;               // about 5 beats a minute: (period x 3) under 2^32
    gz_u32 n = (((period * 3u) >> 5) << 2) >> div;
    if (group == GZ_GROUP_DOTTED) n += n >> 1;
    else if (group == GZ_GROUP_TRIPLET) n -= gz_udiv(n, 3, 0);
    return n;
}
// The division that plays: `div`, or the next slower of its group while the LFO cannot reach it.
static inline int gz_lock_div(gz_u32 period, int div, int group, int wide) {
    gz_u32 least = gz_lock_shortest(wide);
    div = gz_clamp(div, 0, GZ_DIVS - 1);
    while (div > 0 && gz_lock_len(period, div, group) < least) --div;
    return div;
}
// The SPEED (0..8000) whose rise a sample is nearest `up` (GZ_SPEED_UP rises with SPEED): the take-back's.
// v0.1.6: on the range's table.
static inline int gz_speed_of_up(int up, int wide) {
    const int* t = gz_up_tab(wide);
    int lo = 0, hi = 1000;
    if (up <= t[0]) return 0;
    if (up >= t[1000]) return GZ_SPEED_TOP;
    while (hi - lo > 1) { int m = (lo + hi) >> 1; if (t[m] <= up) lo = m; else hi = m; }
    int d = t[hi] - t[lo];
    return (lo << 3) + (int)gz_udiv((gz_u32)(up - t[lo]), (gz_u32)d, 3);
}

// The block's clock: works the cycle out again when the tempo or the division changed (keeping the phase's share of
// the cycle), takes the phase from the free ramp when the lock begins, and sets it back as the phase mode says.
// Answers 1 when the LFO is locked for this block.
// v0.1.6: `wide`, the SPEED range: its top rate decides which divisions the LFO reaches.
static inline int gz_lock_block(GzState* s, const GzClock* c, int wide) {
    if (!c || !c->lock || c->period == 0) { s->lk_on = 0; s->lk_div = -1; return 0; }
    int group = gz_clamp(c->group, 0, GZ_GROUPS - 1);
    int key = gz_clamp(c->div, 0, GZ_DIVS - 1) | (group << 4) | ((wide ? 1 : 0) << 8);
    if (!s->lk_on || key != s->lk_key || c->period != s->lk_period) {
        int div = gz_lock_div(c->period, c->div, group, wide);
        gz_u32 n = gz_lock_len(c->period, div, group), rise;
        int up;
        gz_lock_cycle(n, &up, &rise);
        if (s->lk_on && s->lk_n) {                                 // the same share of the new cycle
            gz_u32 share = gz_udiv(s->lk_ph < s->lk_n ? s->lk_ph : 0u, s->lk_n, 16);   // Q16
            s->lk_ph = (n >> 16) * share + (((n & 0xffffu) * share) >> 16);
        } else {                                                   // from where the free ramp is
            const gz_u32 span = (gz_u32)(GZ_THR_UP - GZ_THR_DN);
            gz_u32 a = (gz_u32)(gz_clamp(s->ramp, GZ_THR_DN, GZ_THR_UP) - GZ_THR_DN);
            gz_u32 fall = (gz_u32)GZ_RESET - (gz_u32)up;
            s->lk_ph = !s->hi ? gz_udiv(a, (gz_u32)up, 8) : rise + gz_udiv(span - a, fall, 8);
            s->lk_notes = c->notes;
        }
        if (s->lk_ph >= n) s->lk_ph = 0;
        s->lk_n = n; s->lk_rise = rise; s->lk_up = up; s->lk_fall = GZ_RESET - up;
        s->lk_period = c->period; s->lk_key = key; s->lk_div = div; s->lk_speed = gz_speed_of_up(up, wide);
        s->lk_on = 1;
    }
    // (the phase is the block's first sample's: each step moves it on 4 samples and sets the ramp there)
    if (c->phase == GZ_PHASE_NOTE && c->notes != s->lk_notes) s->lk_ph = 0;     // v0.1.7: any other value is FREE
    s->lk_notes = c->notes;
    return 1;
}

// v0.1.5: the block's frames, apart from its setup. GzLoop holds what the frame loop reads and moves on; gz_frames_c
// is the reference (the C of v0.1.4, unchanged), gz_frames_vca / gz_frames_vcf the Blackfin assembly of the same steps
// (gristle_bfin.h, written by opt/asm/gen_bfin.py; built with GZ_ASM on the unit). The offsets are the assembly's.
// v0.1.5: the constants the assembly reads (gristle_bfin.h; the offsets are gen_bfin.py's K, 4 bytes each). The first
// 16 words (offsets up to 60, the reach of a load in a parallel slot): those of every sample.
static const int GZ_ASM_K[] = {
    GZ_R4558_HI - GZ_KNEE, GZ_R4558_LO + GZ_KNEE, 4 << 24, -(4 << 24),             // 0 HIK, 4 LOK, 8 V4, 12 NV4
    (GZ_HP_EB << 16) | GZ_HP_EA, (GZ_DC_E << 16) | GZ_VCA_DIV15,                    // 16 HP, 20 M1
    14680064, -14680064, 1 << 29, -(1 << 29), 0, GZ_NV_VCA,                        // 24 CLIP, 28 NCLIP, 32 Y29, 36 NY29, 40 ZERO, 44 NV
    -(1 << 25), -(10 << 27), -(5 << 27), -(24 << 24),                              // 48 ND25, 52 NV10Q27, 56 NV5Q27, 60 NV24
    GZ_MISMATCH, GZ_TANH[256] >> 2, GZ_TANH[256] >> 3,                              // 64 MIS, 68 T2, 72 T3
    9 << 24, 6 << 24, 8 << 24, 10 << 24, 7 << 23, (4 << 24) - 1, (5 << 23) - 1, -(7 << 23),
                                // the VCA's node: 76 A9, 80 V6, 84 A8, 88 A10, 92 H7, 96 BMAX, 100 BLMAX, 104 VLO
    (GZ_B3_22 << 16) | GZ_A0_22, (GZ_AD_BETA22 << 16) | GZ_B2_19, GZ_K_FRAC15, GZ_VGJ, GZ_VTO, 1 << 23, 12 << 24,
    1 << 27, 1 << 25, 10 << 27, 5 << 27, 24 << 24,
                                // the VCF's: 108 F1, 112 F2, 116 F3, 120 VGJ, 124 VTO, 128 SL, 132 V12, 136 Q27, 140 D25,
                                // 144 V10Q27, 148 V5Q27, 152 V24
    GZ_THR_UP, GZ_THR_DN, GZ_RESET, GZ_RAMP_TO_Q2, 7 << 24, 14 << 24, GZ_A_TRI,  // 156 THRUP, 160 THRDN, 164 RESET, 168 RQ2, 172 V7, 176 V14, 180 ATRI
    GZ_TL_HI - GZ_KNEE, GZ_TL_LO + GZ_KNEE, GZ_SQ_HI, GZ_SQ_LO,                  // 184 TLHIK, 188 TLLOK, 192 SQHI, 196 SQLO
    4 * GZ_K_C5R6, 4 * GZ_K_I5, GZ_VD1, GZ_THR_UP - GZ_THR_DN,                   // 200 C5R6X4, 204 I5X4, 208 VD1, 212 SPAN
};

struct GzLoop {
    int vgc, vgc_step;         // 0, 4: the gate control, and its step a frame (set at each LFO step)
    int mix, mix_step;         // 8, 12
    int vfs15, vfs_step;       // 16, 20
    int mant15, lim, nlim, sha;   // 24 .. 36: the assembly's gz_scale: mant >> 15; m clamped to +/-lim, shifted by sha
    int pk, past;              // 40, 44: out: the peak, the samples past a knee
    const short* ratio; const short* ratio_lo;   // 48, 52
    int one15;                 // 56: 32768
    int* left; int* right;     // 60, 64
    int frames;                // 68
    int locked;                // 72: the LFO's step: gz_lock_step (1) or gz_lfo_step (0)
    int mant, shift;           // 76, 80: the take-back (gz_exp2)
    int up, wave, vshp, wv, dec, dd, vb, kb4;   // 84 .. 112: the LFO's
    const int* k;              // 116: the assembly's constants (GZ_ASM_K)
    const int* tanh; const int* softplus; const int* tri;   // 120, 124, 128
    int pkd;                   // 132: v0.1.6, out: the dry's peak (the level cap)
};

static inline void gz_frames_c(GzState* s, GzLoop* a, int mode) {
    int* left = a->left; int* right = a->right;
    gz_u32 frames = (gz_u32)a->frames;
    int vgc = a->vgc, vgc_step = a->vgc_step, mix = a->mix, mix_step = a->mix_step, vfs15 = a->vfs15, vfs_step = a->vfs_step;
    int mant = a->mant, shift = a->shift, pk = a->pk, past = a->past, pkd = a->pkd;
    int up = a->up, wave = a->wave, vshp = a->vshp, wv = a->wv, dec = a->dec, dd = a->dd, vb = a->vb, kb4 = a->kb4;
    for (gz_u32 k = 0; k < frames; ++k) {
        if ((k & 3) == 0) {                                        // the LFO's step; the gate moves on in between
            int to = a->locked ? gz_lock_step(s, wave, vshp, wv, dec, dd, vb, kb4) : gz_lfo_step(s, up, wave, vshp, wv, dec, dd, vb, kb4);
            vgc_step = (to - vgc) >> 2;
        }
        vgc += vgc_step;
        for (int c = 0; c < 2; ++c) {
            int* buf = c ? right : left;
            int x = buf[k] >> 7;                                   // Q24 of full scale
            int ax = x < 0 ? -x : x;                               // v0.1.6: the dry's peak (the level cap)
            if (ax > pkd) pkd = ax;
            int vin = gz_mulq15(x, vfs15) * 4;
            int yd = gz_audio(&s->ch[c], vin, c ? vgc - GZ_MISMATCH : vgc, mode, &past);
            int y = gz_scale(yd, mant, shift);
            int ay = y < 0 ? -y : y;
            if (ay > pk) pk = ay;
            int out = mix == 32768 ? y : gz_mulq15(x, 32768 - mix) + gz_mulq15(y, mix);
            buf[k] = (int)((gz_u32)gz_out_clip(out) << 7);         // |x| <= 1 and |y| <= 4 full scale: no clamp
        }
        mix += mix_step;
        vfs15 += vfs_step;
    }
    a->vgc = vgc; a->vgc_step = vgc_step; a->mix = mix; a->vfs15 = vfs15; a->pk = pk; a->past = past; a->pkd = pkd;
}

#if defined(GZ_ASM)
extern "C" void gz_frames_vca(GzState* s, GzLoop* a);
extern "C" void gz_frames_vcf(GzState* s, GzLoop* a);
// the offsets gen_bfin.py writes into the assembly (its GzLoop, GzState and GzChan numbers)
#define GZ_AT(t, f) __builtin_offsetof(t, f)
static_assert(GZ_AT(GzLoop, vgc) == 0 && GZ_AT(GzLoop, vgc_step) == 4 && GZ_AT(GzLoop, mix) == 8 && GZ_AT(GzLoop, mix_step) == 12
              && GZ_AT(GzLoop, vfs15) == 16 && GZ_AT(GzLoop, vfs_step) == 20 && GZ_AT(GzLoop, mant15) == 24 && GZ_AT(GzLoop, lim) == 28
              && GZ_AT(GzLoop, nlim) == 32 && GZ_AT(GzLoop, sha) == 36 && GZ_AT(GzLoop, pk) == 40 && GZ_AT(GzLoop, past) == 44
              && GZ_AT(GzLoop, ratio) == 48 && GZ_AT(GzLoop, ratio_lo) == 52 && GZ_AT(GzLoop, one15) == 56 && GZ_AT(GzLoop, left) == 60
              && GZ_AT(GzLoop, right) == 64 && GZ_AT(GzLoop, frames) == 68 && GZ_AT(GzLoop, locked) == 72 && GZ_AT(GzLoop, up) == 84
              && GZ_AT(GzLoop, wave) == 88 && GZ_AT(GzLoop, vshp) == 92 && GZ_AT(GzLoop, wv) == 96 && GZ_AT(GzLoop, dec) == 100
              && GZ_AT(GzLoop, dd) == 104 && GZ_AT(GzLoop, vb) == 108 && GZ_AT(GzLoop, kb4) == 112 && GZ_AT(GzLoop, k) == 116
              && GZ_AT(GzLoop, tanh) == 120 && GZ_AT(GzLoop, softplus) == 124 && GZ_AT(GzLoop, tri) == 128
              && GZ_AT(GzLoop, pkd) == 132, "GzLoop as gen_bfin.py has it");
static_assert(GZ_AT(GzState, ch) == 4 && sizeof(GzChan) == 24 && GZ_AT(GzChan, hp_x1) == 0 && GZ_AT(GzChan, hp_y1) == 4
              && GZ_AT(GzChan, s3) == 8 && GZ_AT(GzChan, s2) == 12 && GZ_AT(GzChan, dc_x1) == 16 && GZ_AT(GzChan, dc_y1) == 20
              && GZ_AT(GzState, ramp) == 52 && GZ_AT(GzState, hi) == 56 && GZ_AT(GzState, tri) == 60 && GZ_AT(GzState, cy) == 64
              && GZ_AT(GzState, cz) == 68 && GZ_AT(GzState, lfo) == 72 && GZ_AT(GzState, lk_ph) == 108 && GZ_AT(GzState, lk_n) == 112
              && GZ_AT(GzState, lk_rise) == 116 && GZ_AT(GzState, lk_up) == 120 && GZ_AT(GzState, lk_fall) == 124, "GzState as gen_bfin.py has it");
static_assert(sizeof(GZ_ASM_K) == 216, "GZ_ASM_K as gen_bfin.py has it");
#undef GZ_AT
#endif

// v0.1.6 (Krikor 2026-12-20, the INPUT modes, as The Ring's v0.13): the unit's live input (`ext`, 64 frames interleaved
// L/R, Q1.31) in the place's own sound's place (add 0), or added to it with saturation (add 1). Before the block.
static inline int gz_sat_add(int a, int b) {
    int s = (int)((gz_u32)a + (gz_u32)b);
    if (((a ^ s) & (b ^ s)) < 0) s = a < 0 ? (int)0x80000000u : 0x7fffffff;
    return s;
}
struct GzTakeArgs { int* left; int* right; const int* ext; gz_u32 frames; gz_u32 add; };   // gz_take_bfin's
static inline void gz_take_input_c(int* left, int* right, const int* ext, gz_u32 frames, int add) {
    if (add) for (gz_u32 k = 0; k < frames; ++k) { left[k] = gz_sat_add(left[k], ext[2 * k]); right[k] = gz_sat_add(right[k], ext[2 * k + 1]); }
    else for (gz_u32 k = 0; k < frames; ++k) { left[k] = ext[2 * k]; right[k] = ext[2 * k + 1]; }
}
#if defined(GZ_ASM)
extern "C" void gz_take_bfin(GzTakeArgs* a);
#endif
static inline void gz_take_input(int* left, int* right, const int* ext, gz_u32 frames, int add) {
#if defined(GZ_ASM)
    if (frames) { GzTakeArgs a; a.left = left; a.right = right; a.ext = ext; a.frames = frames; a.add = (gz_u32)(add != 0);
                  gz_take_bfin(&a); return; }
#endif
    gz_take_input_c(left, right, ext, frames, add);
}

// One block of up to 64 frames of Q1.31 stereo audio, in place. v0.1.4: with the clock (0: none, the LFO free).
static inline void gz_block_clock(GzState* s, int* left, int* right, gz_u32 frames, const GzValues* v, const GzClock* clk) {
    if (s->magic != (gz_u32)GZ_MAGIC) gz_start(s, v);
    if (frames > (gz_u32)GZ_FRAMES) frames = GZ_FRAMES;
    int wave = gz_clamp(v->wave, 0, 3), mode = v->mode ? GZ_MODE_VCF : GZ_MODE_VCA;
    int up = gz_speed_tab(gz_up_tab(v->wide), v->speed);
    int locked = gz_lock_block(s, clk, v->wide);
    int b = gz_clamp(v->bias, 0, 1000), dp = gz_pos1000(gz_clamp(v->depth, 0, 1000));
    int vb = GZ_BIAS_V[b], kb = GZ_BIAS_K[b], dd = gz_table1(GZ_DEPTH_D, 101, dp);
    int vshp = gz_shape_v(v->shape);
    int vfs_to = gz_table1(GZ_DRIVE_VFS15, 101, gz_pos1000(gz_clamp(v->drive, 0, 1000)));
    int vfs15 = s->vfs, vfs_step = (vfs_to - vfs15) >> 6;          // DRIVE ramped over the block, as MIX
    // the take-back, smoothed: a quarter of the way a block (about 5 ms a step, 20 ms in all)
    int lg_to = gz_out_lg_at(v, locked ? s->lk_speed : v->speed);
    s->out_lg += (lg_to - s->out_lg) >> 2;
    int mant, shift;
    gz_exp2(s->out_lg + s->cap_lg, &mant, &shift);                // v0.1.6: and the level cap
    int mix_to = gz_q15_1000(gz_clamp(v->mix, 0, 1000)), mix = s->mix, mix_step = (mix_to - mix) >> 6;

    GzLoop a;
    a.left = left; a.right = right; a.frames = (int)frames; a.locked = locked;
    a.vgc = s->vg; a.vgc_step = 0; a.mix = mix; a.mix_step = mix_step; a.vfs15 = vfs15; a.vfs_step = vfs_step;
    a.mant = mant; a.shift = shift; a.pk = 0; a.past = 0; a.pkd = 0;
    a.up = up; a.wave = wave; a.vshp = vshp; a.wv = gz_table1(GZ_DEPTH_WV, 101, dp); a.dec = gz_table1(GZ_DEPTH_DEC, 101, dp);
    a.dd = dd; a.vb = vb; a.kb4 = 4 * kb;
    // gz_scale as the assembly does it: m clamped to +/-lim, then shifted (left by shift, or right by -shift)
    a.mant15 = mant >> 15;
    a.lim = shift > 0 ? (4 << 24) >> shift : (shift < -31 ? 0 : 0x7fffffff);
    a.nlim = -a.lim; a.sha = gz_clamp(shift, -31, 31); a.one15 = 32768;
    a.k = GZ_ASM_K; a.tanh = GZ_TANH; a.ratio = GZ_RATIO_VCA; a.ratio_lo = GZ_RATIO_VCA_LO; a.softplus = GZ_SOFTPLUS; a.tri = GZ_TRI;
#if defined(GZ_ASM)
    if (mode == GZ_MODE_VCA) gz_frames_vca(s, &a); else gz_frames_vcf(s, &a);
#else
    gz_frames_c(s, &a, mode);
#endif
    s->mix = mix_to;
    s->vfs = vfs_to;
    s->peak = a.pk >> 9;
    gz_cap_after(s, a.pkd, a.pk);                                  // v0.1.6
    s->clip = a.past;
    s->led = (s->ramp >> 4) > GZ_LED_ON;
    s->vg = a.vgc;
}

static inline void gz_block(GzState* s, int* left, int* right, gz_u32 frames, const GzValues* v) {
    gz_block_clock(s, left, right, frames, v, 0);
}

// The page's numbers: the LFO's rate in hundredths of a hertz.
static inline int gz_rate_hz100(int speed, int wide) { return gz_speed_tab(wide ? GZ_SPEED_HZ100_W : GZ_SPEED_HZ100, speed); }

// v0.1.4, the page's "BIAS clean" (shift + a click of grey, Krikor 2026-12-15): the BIAS (0..1000) that sets the
// middle of the gate control's swing (the wave's highest and lowest at the DEPTH pot, as the control network passes
// them at `speed`; the same DC model as the take-back's) nearest the middle of the FET's working range: pinch-off
// (GZ_VTO, -3.0 V) to fully open (0 V). The step at the triangle's reset stays: BIAS only moves the swing.
enum { GZ_GATE_CLEAN = GZ_VTO >> 1 };                     // -1.5 V
static inline int gz_gate_mid(const GzValues* v, int speed, int b) {
    int w = gz_clamp(v->wave, 0, 3), ac = gz_speed_tab(gz_ac_tab(v->wide), speed);
    int lo = GZ_LFO_MEAN[w] + gz_mul30(GZ_LFO_MIN[w] - GZ_LFO_MEAN[w], ac);
    int hi = GZ_LFO_MEAN[w] + gz_mul30(GZ_LFO_MAX[w] - GZ_LFO_MEAN[w], ac);
    int vw = gz_mul30((lo >> 1) + (hi >> 1), gz_table1(GZ_DEPTH_D, 101, gz_pos1000(gz_clamp(v->depth, 0, 1000))));
    return GZ_BIAS_DC[b] + gz_mul30(vw, GZ_BIAS_WD[b]) + GZ_VD1;
}
static inline int gz_bias_clean(const GzValues* v, int speed) {
    int best = 0, err = 0x7fffffff;
    for (int b = 0; b <= 1000; ++b) {
        int e = gz_gate_mid(v, speed, b) - (int)GZ_GATE_CLEAN;
        if (e < 0) e = -e;
        if (e < err) { err = e; best = b; }
    }
    return best;
}

#endif
