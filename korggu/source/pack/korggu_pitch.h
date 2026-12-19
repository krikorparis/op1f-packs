// korggu_pitch.h: the tuner's ear. Pure integer code, no base helper: the same file runs on the unit (with the
// sums of squared differences in Blackfin assembly, korggu_bfin.s) and on a computer (the C reference below), so that
// the computer's tests (test_pitch.cpp) and the simulator's proof (bfin_opt/) check what the unit runs.
//
// How it hears a note, on the display thread (the audio thread only fills the ring, korggu.cpp):
//   1. a snapshot of the last KG_SNAP frames of the ring (mono, 16 bits, 44,100 a second), and its peak: below the
//      GATE, nothing is heard
//   2. the snapshot brought to a peak of 4,096 .. 8,191 (a shift), so the sums below never pass the accumulators
//   3. a coarse period: YIN (de Cheveigne & Kawahara 2002: the difference function, its cumulative mean normalised
//      form, the first dip under 0.15, its local minimum) on the snapshot taken down to 11,025 a second (sums of 4),
//      a 512-sample window, periods 4 .. 394 samples there (2,756 .. 28 Hz), interpolated by a parabola
//   4. the period refined at full rate, four times: the difference function at k periods (k the most periods that fit
//      64, 256, 1024 and 3400 frames), 5 lags around k x the period, the minimum interpolated by a parabola, the new
//      period = that lag / k. Each stage multiplies the precision by about 4; the last measures across ~3400 frames
//      (77 ms), where an error of 1/50 of a frame is under 0.01 cent at 440 Hz
//   5. the frequency against A4 (REF, in tenths of a hertz) in hundredths of a cent, by log2 in Q24 (a 257-entry
//      table, interpolated), with no division: log2(44100 x 10 x 256 x k) - log2(lag in 256ths) - log2(REF x 10)
// Nothing divides by a variable but kg_udiv (shift and subtract), nothing multiplies in 64 bits, no float.
#pragma once

typedef unsigned int kg_u32;

enum {
    KG_RATE = 44100,          // the effect's frames a second (docs/level-6.md, level-8.md: 64-frame blocks at 44,100)
    KG_RING = 8192, KG_RING_MASK = KG_RING - 1,
    KG_SNAP = 5632,           // frames analysed (128 ms): the last refinement's window + its longest lag + 5
    KG_W = 512,               // coarse windows: at 44,100 a second for the high notes, at 11,025 for the rest
    KG_FMIN = 4, KG_FMAX = 72,  // the high search, at 44,100: periods 4 .. 72 frames (11 kHz .. 613 Hz)
    KG_TMIN = 15, KG_TMAX = 394,   // the low search, at 11,025: 15 .. 394 samples (735 .. 28 Hz)
    KG_DECN = KG_W + KG_TMAX + 2,
    KG_W2 = 2048,             // refinement window, at 44,100 a second
    KG_STAGES = 4,
    KG_THR = 614,             // YIN's threshold, 0.15 in 4096ths
    KG_WEAK = 1434,           // no dip under 0.15: the global minimum is still taken under 0.35
    KG_PAD = 8                // samples readable past every buffer (the assembly reads two ahead)
};

static const kg_u32 KG_TARGET[KG_STAGES] = { 64, 256, 1024, 3400 };

// The sum of (a[i] - b[i])^2 for i < n (n even, at least 2), shifted right by 8. Inputs within +-16,383, n at most
// 2048 with inputs within +-8,191, or n at most 512 within +-16,383: the sum stays under 2^39, the accumulators' room.
// The assembly reads two samples past the end of each input.
static inline kg_u32 kg_sqdiff_c(const short* a, const short* b, kg_u32 n) {
    kg_u32 lo = 0, hi = 0;
    for (kg_u32 i = 0; i < n; ++i) {
        int d = (int)a[i] - (int)b[i];
        kg_u32 s = (kg_u32)(d * d), t = lo + s;
        hi += t < lo ? 1u : 0u;
        lo = t;
    }
    return (hi << 24) | (lo >> 8);
}

#if defined(__bfin__) && defined(KG_ASM)
extern "C" kg_u32 kg_sqdiff_bfin(const short* a, const short* b, kg_u32 n);
#define kg_sqdiff kg_sqdiff_bfin
#else
#define kg_sqdiff kg_sqdiff_c
#endif

// n / d for d > 0, by shift and subtract (32 turns): the pack links no division helper.
static inline kg_u32 kg_udiv(kg_u32 n, kg_u32 d) {
    kg_u32 q = 0, r = 0;
    for (int i = 31; i >= 0; --i) {
        r = (r << 1) | ((n >> i) & 1u);
        if (r >= d) { r -= d; q |= 1u << i; }
    }
    return q;
}

#include "korggu_log2.h"    // KG_LOG2_Q24[257]: log2(1 + i / 256) in Q24 (gen_tables.py)

// log2(x) in Q24 for x >= 1.
static inline int kg_log2_q24(kg_u32 x) {
    int e = 31;
    while (!(x & 0x80000000u)) { x <<= 1; --e; }
    kg_u32 i = (x >> 23) & 255u, f = (x >> 15) & 255u;
    int a = KG_LOG2_Q24[i], b = KG_LOG2_Q24[i + 1];
    return (e << 24) + a + (((b - a) * (int)f + 128) >> 8);
}

// The parabola through (-1, a), (0, b), (1, c) with b the least: its vertex in 256ths of a step, -128 .. 128.
static inline int kg_vertex_q8(kg_u32 a, kg_u32 b, kg_u32 c) {
    while (a > 0x3fffffu || c > 0x3fffffu) { a >>= 1; b >>= 1; c >>= 1; }   // room for the shifts below
    int num = (int)a - (int)c, den = (int)a + (int)c - 2 * (int)b;
    if (den <= 0) return 0;
    kg_u32 mag = kg_udiv((kg_u32)(num < 0 ? -num : num) << 7, (kg_u32)den);
    if (mag > 128u) mag = 128u;
    return num < 0 ? -(int)mag : (int)mag;
}

struct KgHeard {
    int voiced;               // 1: a note was heard
    int cents;                // hundredths of a cent above A4 (REF): 0 is A4, 100 00 a semitone
    int clarity;              // YIN's dip, 0 (perfect) .. 4096, in 4096ths
    int peak;                 // the snapshot's peak, 0 .. 32767
    kg_u32 lag_q8, k;         // the last stage's lag (256ths of a frame) and periods in it
};

struct KgWork {
    short x[KG_SNAP + KG_PAD];    // the snapshot, scaled
    short y[KG_DECN + KG_PAD];    // taken down to 11,025 a second
    kg_u32 d[KG_TMAX + 2];
    kg_u32 num[KG_TMAX + 2], den[KG_TMAX + 2];   // YIN's normalised difference = num / den (see kg_cm)
};

// YIN's normalised difference at tau in 4096ths (4096 where the sum is still 0)
static inline kg_u32 kg_cm(const KgWork* w, int tau) {
    return w->den[tau] ? kg_udiv(w->num[tau], w->den[tau]) : 4096u;
}

// A coarse period in `y`'s samples, in 256ths: YIN over periods tmin .. tmax (window KG_W from y[0]), 0 when no dip
// under the threshold (or, with `weak`, no minimum under KG_WEAK). `clarity` gets YIN's dip in 4096ths.
static kg_u32 kg_coarse(KgWork* w, const short* y, int tmin, int tmax, int weak, int* clarity) {
    // YIN's normalised difference at tau, in 4096ths, is floor(num / den) with num = (d >> 10) x tau and den = the
    // running sum of d >> 10, shifted right by 12. It is only divided where a value is needed (the dip found, the
    // weak pick): "under the threshold" is num < KG_THR x den, the same test without the division.
    kg_u32 cum = 0;
    int found = 0;
    w->d[0] = 0;
    for (int tau = 1; tau <= tmax + 1; ++tau) {
        kg_u32 d = kg_sqdiff(y, y + tau, KG_W);
        w->d[tau] = d;
        cum += d >> 10;
        kg_u32 den = cum >> 12, num = (d >> 10) * (kg_u32)tau;
        w->num[tau] = num;
        w->den[tau] = den;
        if (tau < tmin || tau > tmax) continue;
        if (found) {
            if (kg_cm(w, tau) < kg_cm(w, found)) found = tau;
            else break;                                   // past the dip's bottom
        } else if (den && num < (kg_u32)KG_THR * den) {
            found = tau;
        }
    }
    if (!found) {
        if (!weak) return 0;
        kg_u32 best = 0xffffffffu;                        // the weak pick: the least of them all
        for (int tau = tmin; tau <= tmax; ++tau) { kg_u32 c = kg_cm(w, tau); if (c < best) { best = c; found = tau; } }
        if (best >= (kg_u32)KG_WEAK || found == 0) return 0;
    }
    if (found >= tmax + 1) return 0;
    if (found == tmax && kg_cm(w, tmax + 1) < kg_cm(w, tmax)) return 0;   // the dip goes on past tmax: not ours
    *clarity = (int)kg_cm(w, found);
    // the dip's bottom in the difference function itself (the normalised one's may sit a step off)
    if (found > tmin && w->d[found - 1] < w->d[found]) --found;
    else if (w->d[found + 1] < w->d[found] && found + 1 <= tmax) ++found;
    if (found + 1 > tmax + 1) return 0;
    int v = kg_vertex_q8(w->d[found - 1], w->d[found], w->d[found + 1]);
    return (kg_u32)(found * 256 + v);
}

// The difference function at full rate for lags lo .. lo + 4: the latest KG_W2 frames against those `lag` before.
static void kg_five(const short* end, kg_u32 lo, kg_u32* out) {
    const short* b = end - KG_W2;
    for (kg_u32 i = 0; i < 5u; ++i) out[i] = kg_sqdiff(b - (lo + i), b, KG_W2);
}

// One refinement: `p16` the period in 65536ths of a frame, `k` periods. Answers the lag at the minimum in 256ths, 0
// when the minimum stays at an edge.
static kg_u32 kg_refine(const short* end, kg_u32 p16, kg_u32 k) {
    kg_u32 l8 = ((p16 >> 4) * k) >> 4;            // k x the period in 256ths
    kg_u32 l0 = (l8 + 128u) >> 8;
    if (l0 < 4u) return 0;
    kg_u32 lo = l0 - 2u, d[5];
    for (int moves = 0; moves < 4; ++moves) {
        if (lo < 2u || lo + 4u + (kg_u32)KG_W2 > (kg_u32)KG_SNAP) return 0;
        kg_five(end, lo, d);
        int m = 0;
        for (int i = 1; i < 5; ++i) if (d[i] < d[m]) m = i;
        if (m == 0) { lo -= 2u; continue; }
        if (m == 4) { lo += 2u; continue; }
        return ((lo + (kg_u32)m) << 8) + (kg_u32)kg_vertex_q8(d[m - 1], d[m], d[m + 1]);
    }
    return 0;
}

// The snapshot (the last KG_SNAP frames, oldest first, as the ring holds them) heard against REF (tenths of a hertz)
// with the gate `gate` (a peak, 0 .. 32767). Writes w->x and w->y.
static void kg_hear(KgWork* w, const short* snap, int ref10, int gate, KgHeard* out) {
    out->voiced = 0;
    out->clarity = 4096;
    int peak = 0;
    for (int i = KG_SNAP - 4 * KG_DECN; i < KG_SNAP; ++i) {
        int a = snap[i] < 0 ? -snap[i] : snap[i];
        if (a > peak) peak = a;
    }
    out->peak = peak;
    if (peak < gate || peak < 8) return;
    // to a peak of 4,096 .. 8,191
    int up = 0, down = 0;
    while ((peak << up) < 4096) ++up;
    while ((peak >> down) > 8191) ++down;
    if (down) for (int i = 0; i < KG_SNAP; ++i) w->x[i] = (short)(snap[i] >> down);
    else if (up) for (int i = 0; i < KG_SNAP; ++i) w->x[i] = (short)(snap[i] << up);
    else if (snap != w->x) for (int i = 0; i < KG_SNAP; ++i) w->x[i] = snap[i];
    for (int i = KG_SNAP; i < KG_SNAP + KG_PAD; ++i) w->x[i] = 0;
    // to 11,025 a second: the last 4 x KG_DECN frames, sums of 4 halved (within +-16,382)
    const short* from = w->x + KG_SNAP - 4 * KG_DECN;
    for (int j = 0; j < KG_DECN; ++j) {
        const short* q = from + 4 * j;
        w->y[j] = (short)(((int)q[0] + q[1] + q[2] + q[3]) >> 1);
    }
    for (int j = KG_DECN; j < KG_DECN + KG_PAD; ++j) w->y[j] = 0;
    // the high notes first, at full rate (the first dip wins, as in YIN), then the rest at 11,025 a second
    int clarity = 4096;
    kg_u32 p16 = 0;
    kg_u32 f8 = kg_coarse(w, w->x + KG_SNAP - KG_W - KG_FMAX - 4, KG_FMIN, KG_FMAX, 0, &clarity);
    if (f8) p16 = f8 << 8;
    else {
        kg_u32 t8 = kg_coarse(w, w->y, KG_TMIN, KG_TMAX, 1, &clarity);
        if (t8 == 0) return;
        p16 = t8 << 10;                           // to full rate, in 65536ths: x 4 x 256
    }
    out->clarity = clarity;
    const short* end = w->x + KG_SNAP;
    kg_u32 lag8 = 0, k = 0;
    for (int s = 0; s < KG_STAGES; ++s) {
        kg_u32 kk = kg_udiv(KG_TARGET[s] << 8, p16 >> 8);
        if (kk < 1u) continue;
        kg_u32 l8 = kg_refine(end, p16, kk);
        if (l8 == 0) return;
        lag8 = l8; k = kk;
        p16 = kg_udiv(l8 << 8, kk);              // l8 < 3500 x 256: room for << 8
    }
    if (k == 0) return;
    out->lag_q8 = lag8;
    out->k = k;
    // octaves above REF in Q24: log2(44100 x 10 x 256) + log2(k) - log2(lag in 256ths) - log2(REF x 10)
    int oct = kg_log2_q24((kg_u32)KG_RATE * 10u) + (8 << 24) + kg_log2_q24(k) - kg_log2_q24(lag8) - kg_log2_q24((kg_u32)ref10);
    out->cents = ((oct >> 8) * 1875) >> 10;        // x 120,000 / 2^24: hundredths of a cent
    out->voiced = 1;
}
