// ringmod_dsp.h: the MF-102 ring modulator's sound, in fixed point, for the audio thread.
//
// The circuit (Moog MOOGERFOOGER RING MODULATOR, PCB 11-330D), stage by stage:
//   input     C1 10n / R2 1M high-pass (15.9 Hz)
//   DRIVE     U1A, gain 1 + P1 / R3 (P1 50k audio taper, R3 1.5k: 0 to +30.7 dB), soft clipping at the TL072's
//             rails on +/-9 V (+7.6 V / -7.3 V, 0.8 V knee)
//   LEVEL     peak of the drive stage's output (Q1, C4 100u, R7 4.7k: 0.47 s release); the LED is green above
//             0.096 V, amber (green and red) above 1.06 V and red above 2.02 V (R11/R10/R9/R8 ladder from +5 V)
//   OTAs      wet path C7 220n, R16 33k into 680 ohm (U4A/U4B); dry path R12 68k into 680 ohm (U5A). Each LM13600 gives
//             Iabc x tanh(Vin / 2Vt): the wet OTAs see twice the dry OTA's signal, so they saturate first
//   carrier   U7A/U7B OTA integrator and Schmitt trigger: a triangle, 0.6-80 Hz (LO) or 30 Hz-4 kHz (HI),
//             exponential FREQUENCY; U10A buffers it into the U11A/U11B pair, whose tanh rounds it into the
//             "sine-like" carrier (drive 1.4, about 1.4 % THD). The Schmitt delay pulls the top of the range down a
//             little. The pair steers the two wet OTAs' currents in opposite directions: out = tail x tanh(audio) x tanh(carrier)
//   MIX       U11C/U11D, a PNP pair with 470 ohm emitter resistors, shares one current between the ring-mod tail and
//             the dry OTA: a current-steering crossfade (table RM_MIX)
//   LFO       U9A/U9B triangle and square, 0.1-25 Hz; "sine" is the triangle rounded by the U5B OTA; AMOUNT sweeps the
//             carrier up to 3 octaves (+/-1.5)
//   leaks     residual CARRIER NULL (VR1) offset: carrier bleed; residual PROG NULL (VR2): audio bleed
//   drift     a slow random walk of both exponential converters
//
// Units: volts in Q16 (65536 = 1 V); tanh arguments in Q12; gains and tanh outputs in Q15. One instance per place
// lives in the effect's working memory (RmState). No float, no division other than by a power of two, no 64-bit
// product, no branch on the signal in the inner loop other than the clipping tests.
#ifndef RINGMOD_DSP_H
#define RINGMOD_DSP_H

#include "ringmod_tables.h"

typedef unsigned int rm_u32;

enum { RM_FRAMES = 64, RM_MAGIC = 0x4d463032 };   // "MF02"

struct RmState {
    rm_u32 magic;
    int in_x1, in_y1;          // input high-pass, volts Q16
    int wet_x1, wet_y1;        // wet high-pass
    int dc_x1, dc_y1;          // output DC blocker, Q15
    rm_u32 c_phase, l_phase;   // carrier and LFO phases, 2^32 a cycle
    rm_u32 c_inc;              // the carrier's phase step at the end of the last block
    int drift_c, drift_l;      // octaves Q16
    rm_u32 rng;
    int mix_f;                 // share of the current for the ring, Q15, at the end of the last block
    int drive_g;               // drive gain Q8
    int out_g;                 // output gain Q13
    int peak;                  // volts Q16, the LEVEL LED's peak detector
    int lfo;                   // the LFO's value at the last block, Q15 (the LFO LED)
};

// The knob values and the more values, in the effect's own numbers.
struct RmValues { int freq, mix, rate, amount, drive, range, wave, output; };

static inline int rm_clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

// x (up to 2^30) times c (Q15, 0 to 32768) >> 15 with no 64-bit product, rounded to the nearest: a filter's feedback
// would otherwise add up the truncation's half step into an offset (1/(1-a) of it: -0.035 full scale at 3 Hz).
static inline int rm_mulq15(int x, int c) {
    return (x >> 15) * c + (((x & 0x7fff) * c + 16384) >> 15);
}

// tanh of a Q12 argument, Q15, linear between the table's points.
static inline int rm_tanh(int a) {
    a = rm_clamp(a + 16384, 0, 32767);
    int i = a >> 6, f = a & 63;
    int t0 = RM_TANH[i], t1 = RM_TANH[i + 1];
    return t0 + (((t1 - t0) * f) >> 6);
}

// A phase step of `base` raised by `oct` octaves (Q16, either sign), held below 16 kHz.
static inline rm_u32 rm_raise(rm_u32 base, int oct) {
    int n = oct >> 16;                          // whole octaves (arithmetic shift: floor)
    rm_u32 frac = (rm_u32)oct & 0xffffu;
    rm_u32 i = frac >> 8, f = frac & 255u;
    rm_u32 e = RM_EXP2[i] + (((RM_EXP2[i + 1] - RM_EXP2[i]) * f) >> 8);    // 2^frac, Q15
    rm_u32 inc = (((base >> 16) * e) << 1) + (((base & 0xffffu) * e) >> 15);
    const rm_u32 most = 1558000000u;            // 16 kHz
    if (n >= 0) {
        if (n > 12 || inc > (most >> n)) return most;
        inc <<= n;
    } else {
        inc = n < -31 ? 0u : inc >> (-n);
    }
    return inc;
}

static inline int rm_noise(rm_u32* rng) {      // -32768 .. 32767
    *rng = *rng * 1664525u + 1013904223u;
    return (int)(*rng >> 16) - 32768;
}

static inline int rm_triangle(rm_u32 phase) {  // -32768 .. 32766, -1 at phase 0, +1 at a half
    int t = (int)(phase >> 16) - 32768;
    t = t < 0 ? -t : t;
    return 32766 - 2 * t;
}

static inline void rm_start(RmState* s, const RmValues* v) {
    s->magic = RM_MAGIC;
    s->in_x1 = s->in_y1 = s->wet_x1 = s->wet_y1 = s->dc_x1 = s->dc_y1 = 0;
    s->c_phase = 0x40000000u;                    // the carrier starts at 0, rising
    s->l_phase = 0x40000000u;
    s->c_inc = 0;
    s->drift_c = s->drift_l = 0;
    s->rng = 0x6d663130u;
    s->mix_f = RM_MIX[rm_clamp(v->mix, 0, 100)];
    s->drive_g = RM_DRIVE[rm_clamp(v->drive, 0, 100)];
    s->out_g = rm_clamp(v->output, 0, 100) * 164;
    s->peak = 0;
    s->lfo = 0;
}

// One block of 64 frames of Q1.31 audio, in place (mono: the base hands the mean of the two sides).
static inline void rm_block(RmState* s, int* audio, rm_u32 frames, const RmValues* v) {
    if (s->magic != (rm_u32)RM_MAGIC) rm_start(s, v);

    // ---- once a block: drift, LFO, carrier frequency, targets of the ramps
    s->drift_c += ((rm_noise(&s->rng) * 8800 >> 15) - s->drift_c) >> 10;
    s->drift_l += ((rm_noise(&s->rng) * 22000 >> 15) - s->drift_l) >> 10;

    rm_u32 l_inc = rm_raise((rm_u32)RM_INC_LFO, rm_clamp(v->rate, 0, 1000) * RM_OCT_RATE + s->drift_l);
    s->l_phase += l_inc << 6;
    int lt = rm_triangle(s->l_phase), lfo;
    if (v->wave) lfo = (s->l_phase & 0x80000000u) ? 32767 : -32767;
    else lfo = rm_clamp((rm_tanh((lt * 11469) >> 16) * RM_SINE_NORM) >> 15, -32767, 32767);
    s->lfo = lfo;

    int oct = rm_clamp(v->freq, 0, 1000) * RM_OCT_FREQ
            + (((lfo >> 1) * (rm_clamp(v->amount, 0, 100) * RM_OCT_AMOUNT)) >> 14)
            + s->drift_c;
    rm_u32 inc = rm_raise(v->range ? (rm_u32)RM_INC_HI : (rm_u32)RM_INC_LO, oct);
    rm_u32 a = inc >> 16;
    inc -= ((a * a) >> 16) * (rm_u32)RM_SCHMITT;           // the Schmitt trigger's delay
    if (s->c_inc == 0) s->c_inc = inc;
    int inc_step = ((int)(inc - s->c_inc)) >> 6;
    rm_u32 c_inc = s->c_inc;

    int f_to = RM_MIX[rm_clamp(v->mix, 0, 100)], f = s->mix_f, f_step = (f_to - f) >> 6;
    int g_to = RM_DRIVE[rm_clamp(v->drive, 0, 100)], g = s->drive_g, g_step = (g_to - g) >> 6;
    int o_to = rm_clamp(v->output, 0, 100) * 164, o = s->out_g, o_step = (o_to - o) >> 6;
    int peak = rm_mulq15(s->peak, 32667);                  // 64 frames of the 0.47 s release

    int in_x1 = s->in_x1, in_y1 = s->in_y1, wet_x1 = s->wet_x1, wet_y1 = s->wet_y1;
    int dc_x1 = s->dc_x1, dc_y1 = s->dc_y1;
    rm_u32 phase = s->c_phase;

    for (rm_u32 k = 0; k < frames; ++k) {
        int x = audio[k];
        // input: 1.0 full scale = 1.75 V
        int vin = (x >> 14) - (x >> 17);
        int vh = rm_mulq15(in_y1 + vin - in_x1, RM_A_IN);
        in_x1 = vin; in_y1 = vh;

        // DRIVE and the rails
        int vd = ((vh >> 2) * g) >> 6;                    // >> 2 first: no overflow at x34 drive
        if (vd > 445645) vd = 445645 + ((52429 * rm_tanh(((vd - 445645) * 5) >> 6)) >> 15);
        else if (vd < -425984) vd = -425984 - ((52429 * rm_tanh(((-425984 - vd) * 5) >> 6)) >> 15);
        int av = vd < 0 ? -vd : vd;
        if (av > peak) peak = av;

        // the OTAs
        int vw = rm_mulq15(wet_y1 + vd - wet_x1, RM_A_WET);
        wet_x1 = vd; wet_y1 = vw;
        int tw = rm_tanh((vw * RM_WET_ARG) >> 16) - RM_BLEED;
        int td = rm_tanh((vd * RM_DRY_ARG) >> 16);

        // the carrier and its pair
        int tc = rm_tanh((rm_triangle(phase) * 11469) >> 16);
        phase += c_inc;
        c_inc += (rm_u32)inc_step;

        int ring = (tw * (RM_AUDIO_LEAK - tc)) >> 15;
        int sum = ((ring * f) >> 15) + ((td * (32768 - f)) >> 15);
        int y = (sum * RM_OUT_GAIN) >> 14;                 // dry small-signal gain 1, up to ~3 x full scale
        y = (y * o) >> 13;                                  // OUTPUT: 50 = x1

        // DC blocker, then a soft limit above 0.9 full scale (not in the hardware: the OP-1's own full scale)
        int yd = rm_mulq15(dc_y1 + y - dc_x1, RM_A_DC);
        dc_x1 = y; dc_y1 = yd;
        int ay = yd < 0 ? -yd : yd;
        if (ay > 29491) {
            ay = 29491 + ((3277 * rm_tanh((ay - 29491) + ((ay - 29491) >> 2))) >> 15);
            if (ay > 32767) ay = 32767;
            yd = yd < 0 ? -ay : ay;
        }
        audio[k] = (int)((rm_u32)yd << 16);

        f += f_step; g += g_step; o += o_step;
    }

    s->in_x1 = in_x1; s->in_y1 = in_y1; s->wet_x1 = wet_x1; s->wet_y1 = wet_y1;
    s->dc_x1 = dc_x1; s->dc_y1 = dc_y1;
    s->c_phase = phase;
    s->c_inc = inc;
    s->mix_f = f_to; s->drive_g = g_to; s->out_g = o_to;
    s->peak = peak;
}

// What the page shows, from the display thread: the carrier and LFO frequency in tenths of a hertz.
static inline rm_u32 rm_tenths(rm_u32 inc) {      // inc x 44100 x 10 / 2^32
    return (((inc >> 16) * 27563u) >> 12) + (((inc & 0xffffu) * 27563u + (1u << 27)) >> 28);   // 441000 / 2^32 = 27563 / 2^28
}

static inline rm_u32 rm_carrier_tenths(const RmValues* v) {
    int oct = rm_clamp(v->freq, 0, 1000) * RM_OCT_FREQ;
    rm_u32 inc = rm_raise(v->range ? (rm_u32)RM_INC_HI : (rm_u32)RM_INC_LO, oct);
    rm_u32 a = inc >> 16;
    inc -= ((a * a) >> 16) * (rm_u32)RM_SCHMITT;
    return rm_tenths(inc);
}

static inline rm_u32 rm_lfo_tenths(const RmValues* v) {
    return rm_tenths(rm_raise((rm_u32)RM_INC_LFO, rm_clamp(v->rate, 0, 1000) * RM_OCT_RATE));
}

// The LEVEL LED: 0 off, 1 green, 2 amber, 3 red.
static inline int rm_level_led(int peak) {
    return peak > 132383 ? 3 : peak > 69468 ? 2 : peak > 6291 ? 1 : 0;
}

#endif
