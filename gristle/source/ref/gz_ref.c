// gz_ref.c: the Gristleizer, floating-point reference model (see gz_ref.h for the circuit).
#include "gz_ref.h"
#include "gz_q2_table.h"
#include <math.h>

const double GZ_VPOS = 9.0, GZ_VNEG = -8.3;            // 9 V in; the ICL7660S's -9 V less 60 ohm x ~12 mA

// op amps' output limits at these supplies (datasheets: 4558 +/-14 V at +/-15 V; TL074 +/-13.5 V into 10k)
static const double R4558_HI = 9.0 - 1.0, R4558_LO = -8.3 + 1.0;
static const double TL_HI = 9.0 - 1.5, TL_LO = -8.3 + 1.5;
static const double KNEE = 0.25;                         // the last 0.25 V before a rail rounds off

// parts
static const double R1 = 47e3, C1 = 100e-9, R4 = 10e3, R5 = 1e6, R6 = 47e3, R7 = 47e3, R8 = 100e3, R9 = 47e3,
                    R10 = 470e3, R11 = 470.0, R12 = 56e3, R15 = 10e3, R16 = 18e3, R17 = 47e3, R18 = 180e3,
                    R19 = 10e3, R24 = 47e3, R26 = 180e3, R28 = 47e3, C2 = 6.8e-9, C3 = 6.8e-9, C4 = 10e-9,
                    C5 = 100e-9, C6 = 470e-9, C7 = 2.2e-9, P_SPEED = 10e3, P_DEPTH = 10e3, P_BIAS = 100e3;
static const double VOS_IC3A = 3e-3;                     // TL074 input offset (typ 3 mV): the LFO creeps at SPEED 0
static const double VD1 = 0.366;                         // 1N4148 at 8.6 uA (Is 2.52 nA, N 1.752)
static const double VD2 = 0.65;                          // 1N4148 at ~15 mA
static const double VGJ = 0.50;                          // 2N3819 gate junction at 8.6 uA (Is 33.57 fA, N 1)
static const double I_R5 = (9.0 - 0.37) / R5;            // R5's current into the control node through D1 (8.6 uA)
// 2N3819, Vishay's SPICE model: Beta 1.304m, Vto -3, Lambda 2.25m
static const double FET_BETA = 1.304e-3, FET_VTO = -3.0, FET_LAMBDA = 2.25e-3, FET_SUB = 0.04;
// the right side's FET when `mismatch`: it pinches off 0.09 V lower (3 %), two parts from one bag. Done as an offset
// of its gate control, so that the pack's tables serve both sides.
static const double MISMATCH_V = 0.09;
static const double OST_CAL = -2.01;                     // OST wiper volts: the triangle centred on 0 V at SHAPE_CAL
                                                         // (set by gz_ref_selftest's calibration, see README)

static int side_mismatch = 0;

// The most negative value each wave reaches at the DEPTH pot's top (probe, SHAPE_CAL): where the LFO pinches the FET
// hardest, i.e. the loudest point of the VCA. Used by the VCA's level take-back (not in the pedal).
// v0.1.4 (Krikor 2026-12-15: SHAPE fixed where the triangle rises half its cycle, GZ_SHAPE_EVEN = 0.86256): the
// triangle's mean measured again on the pack's LFO at that SHAPE (0.81 Hz: +0.217 V; it was -0.161 V at SHAPE_CAL);
// its lowest value moves by under 0.1 V and is kept. LFO_MAX (v0.1.4): each wave's highest value there, for the page's
// "BIAS clean" (the gate's swing centred in the FET's range).
static const double LFO_MIN[4] = { -4.167, -3.778, -4.071, -1.193 };
static const double LFO_MEAN[4] = { -0.192, 0.192, 0.217, 0.122 };
__attribute__((unused)) static const double LFO_MAX[4] = { 3.778, 4.167, 7.400, 1.316 };
#include <complex.h>
// The control network's gain at f Hz from the DEPTH wiper to the control node (R7, C4, R6, C5, R8 to the BIAS wiper),
// against its DC gain: how much of the LFO's swing reaches the gate at its rate.
static double ctl_ac(double f, double rw_b, double rw_d) {
    double complex s = I * 2 * M_PI * f;
    double complex y4 = s * C4, y5 = s * C5 + 1 / (R8 + rw_b);
    double complex zz = 1 / y5;                       // node Z to ground
    double complex zy = 1 / (y4 + 1 / (R6 + zz));      // node Y to ground (C4 || (R6 + Z))
    double complex h = zy / (zy + R7 + rw_d) * zz / (zz + R6);
    double h0 = (R8 + rw_b) / (R8 + rw_b + R6 + R7 + rw_d);
    return cabs(h) / h0;
}
// the control node's share of the DEPTH wiper and of the BIAS wiper (DC), and R5's offset there
static double ctl_dc(double v_bias, double rw_b, double vw, double rw_d) {
    double ga = 1 / (R8 + rw_b), gb = 1 / (R6 + R7 + rw_d);
    return (v_bias * ga + vw * gb + I_R5) / (ga + gb);
}

static double sat(double x, double hi, double lo) {
    if (x > hi - KNEE) return hi - KNEE + KNEE * tanh((x - (hi - KNEE)) / KNEE);
    if (x < lo + KNEE) return lo + KNEE + KNEE * tanh((x - (lo + KNEE)) / KNEE);
    return x;
}

double gz_taper_a(double x) {                            // 10% at half rotation, two straight segments
    if (x <= 0) return 0;
    if (x >= 1) return 1;
    return x < 0.5 ? x * 0.2 : 0.1 + (x - 0.5) * 1.8;
}

double gz_bias_volts(double b) { return GZ_VPOS + (GZ_VNEG - GZ_VPOS) * b; }

double gz_q2_collector(double vth) {
    double p = (vth - GZ_Q2_LO) / (GZ_Q2_HI - GZ_Q2_LO) * (GZ_Q2_N - 1);
    if (p <= 0) return GZ_Q2[0];
    if (p >= GZ_Q2_N - 1) return GZ_Q2[GZ_Q2_N - 1];
    int i = (int)p; double f = p - i;
    return GZ_Q2[i] + (GZ_Q2[i + 1] - GZ_Q2[i]) * f;
}

// The FET's drain current (drain = node X, source = ground). vgc: the gate as the control holds it (control + VD1).
double gz_fet_id(double vx, double vgc, int side) {
    const double beta = FET_BETA, vto = FET_VTO;
    double vg = side && side_mismatch ? vgc - MISMATCH_V : vgc;
    if (vg > VGJ) vg = VGJ;                              // gate-source junction
    if (vg > vx + VGJ) vg = vx + VGJ;                    // gate-drain junction: the gate follows a low drain
    double vgs, vds, sign;
    if (vx >= 0) { vgs = vg; vds = vx; sign = 1; } else { vgs = vg - vx; vds = -vx; sign = -1; }
    double vov = vgs - vto;
    vov = FET_SUB * log1p(exp(vov / FET_SUB));           // a soft edge at pinch-off (sub-threshold)
    double i = vds < vov ? beta * vds * (2 * vov - vds) : beta * vov * vov;
    i *= 1 + FET_LAMBDA * vds;
    return sign * i + 1e-9 * vx;                         // gmin
}

// node X with a source vth behind rth and the FET to ground: (vth - vx) / rth = id(vx)
static double solve_node(double vth, double rth, double vgc, int side, double guess) {
    double lo = vth < 0 ? vth : 0, hi = vth < 0 ? 0 : vth;   // the solution lies between 0 and vth
    double x = guess < lo || guess > hi ? 0.5 * (lo + hi) : guess;
    for (int it = 0; it < 60; ++it) {
        double f = (vth - x) / rth - gz_fet_id(x, vgc, side);
        if (f > 0) lo = x; else hi = x;
        double h = 1e-6;
        double d = (-(1 / rth) - (gz_fet_id(x + h, vgc, side) - gz_fet_id(x - h, vgc, side)) / (2 * h));
        double nx = x - f / d;
        if (!(nx > lo && nx < hi)) nx = 0.5 * (lo + hi);
        if (fabs(nx - x) < 1e-12) { x = nx; break; }
        x = nx;
    }
    return x;
}

double gz_vca_node(double vth, double vgc, int side) { return solve_node(vth, R4 * R9 / (R4 + R9), vgc, side, 0); }

// The VCA's gain at a gate control voltage, against the FET switched off (1), for a signal of the level the take-back
// is measured with (GZ_REF_FS_VCA of full scale peaks at that DRIVE).
// v0.1.1: the rms ratio of IC2B's output over the whole VCA path (IC2A x11 and its rails, node X, IC2B x10 and its
// rails) for a sawtooth chord at that level, so that it agrees with the DRIVE take-back (measured the same way, FET
// off) when the op amps clip. v0.1 took node X's ratio for one swing, IC2B's clipping left out: at DRIVE 70..100 that
// took back up to 6 dB too much in a tremolo.
static double vca_path_rms(double vgc, double drive_db) {
    enum { N = 2205 };                            // 50 ms: two periods of the chord's lowest note
    static double sig[N]; static int made = 0;
    if (!made) {
        double pk = 0;
        for (int i = 0; i < N; ++i) {
            double t = i / GZ_FS, a = 0;
            static const double F[3] = { 110.0, 164.81, 220.0 };
            for (int v = 0; v < 3; ++v) { double ph = t * F[v] + 0.31 * v; a += 2 * (ph - floor(ph)) - 1; }
            sig[i] = a; if (fabs(a) > pk) pk = fabs(a);
        }
        for (int i = 0; i < N; ++i) sig[i] /= pk;
        made = 1;
    }
    const double vin = GZ_REF_FS_VCA * GZ_VFS_NOMINAL * pow(10, drive_db / 20);
    double a = 0;
    for (int i = 0; i < N; ++i) {
        double vp = sat(11 * sig[i] * vin, R4558_HI, R4558_LO);
        double vx = gz_vca_node(vp * R9 / (R4 + R9), vgc, 0);
        double o = sat(-(R10 / R9) * vx, R4558_HI, R4558_LO);
        a += o * o;
    }
    return sqrt(a / N) + 1e-15;
}
double gz_vca_rel_at(double vgc, double drive_db) {
    static double last_vgc = 1e9, last_db = 1e9, last_rel = 1;      // the knobs rarely move: keep the last answer
    static double off_db = 1e9, off_rms = 1;
    if (vgc == last_vgc && drive_db == last_db) return last_rel;
    if (drive_db != off_db) { off_db = drive_db; off_rms = vca_path_rms(ctl_dc(gz_bias_volts(1.0), 0, 0, 0) + VD1, drive_db); }
    last_vgc = vgc; last_db = drive_db;
    last_rel = vca_path_rms(vgc, drive_db) / off_rms;
    return last_rel;
}
double gz_vca_rel(double vgc) { return gz_vca_rel_at(vgc, -200); }

double gz_speed_hz(double speed) {
    double r = gz_taper_a(speed);
    double i = (-GZ_VNEG * r + VOS_IC3A) / (R12 + P_SPEED * r * (1 - r));
    double up = i / C6;                                  // V/s rising
    double tlo = TL_LO, thi = TL_HI;
    double top = -tlo * R15 / R16, bottom = -thi * R15 / R16;
    double down = ((thi - VD2) / R11 - i) / C6;
    return 1.0 / ((top - bottom) / up + (top - bottom) / down);
}

void gz_ref_start(GzRefState* s) {
    for (int c = 0; c < 2; ++c) { s->hp_x1[c] = s->hp_y1[c] = s->s3[c] = s->s2[c] = s->vx[c] = s->dc_x1[c] = s->dc_y1[c] = 0; }
    s->ramp = 0; s->comp_hi = 0; s->tri = 0; s->cy = 0; s->cz = 0; s->lfo_out = 0; s->led = 0;
    s->started = 1;
}

static double out_clip(double y) {                       // the output soft clipper, as the pack's
    double a = fabs(y);
    if (a > 0.875) a = 0.875 + 0.125 * tanh((a - 0.875) / 0.125);
    return y < 0 ? -a : a;
}

void gz_ref_block(GzRefState* s, const GzRefKnobs* k, float* left, float* right, int frames) {
    if (!s->started) gz_ref_start(s);
    side_mismatch = k->mismatch;
    const double T = 1.0 / GZ_FS;
    // input high-pass coefficient (trapezoidal one-pole)
    const double wc = 2 * GZ_FS * tan(1.0 / (2 * R1 * C1) / GZ_FS);
    const double a_hp = (2 * GZ_FS) / (2 * GZ_FS + wc), b_hp = (2 * GZ_FS - wc) / (2 * GZ_FS + wc);
    const double a_dc = 1 - 2 * M_PI * 5.0 / GZ_FS;      // output DC blocker, 5 Hz
    const double vfs = GZ_VFS_NOMINAL * pow(10, k->drive_db / 20);
    // VCF companion conductances
    const double G2 = 2 * C2 / T, G3 = 2 * C3 / T;
    const double g_lin = 1 / R4 + G3 + G2 * (1 + R10 * G3);
    const double q = (1 / R10) / (G3 + 1 / R10), g_sat = 1 / R4 + q * G3 + G2;
    // the knobs' voltages
    const double r_sp = gz_taper_a(k->speed), v_sp = GZ_VNEG * r_sp, rw_sp = P_SPEED * r_sp * (1 - r_sp);
    const double d = k->depth < 0 ? 0 : k->depth > 1 ? 1 : k->depth, rw_dp = P_DEPTH * d * (1 - d);
    const double v_bias = gz_bias_volts(k->bias), rw_b = P_BIAS * k->bias * (1 - k->bias);
    const double v_shp = GZ_VPOS + (GZ_VNEG - GZ_VPOS) * (1 - k->shape);   // trimmer: 0 = -V, 1 = +V
    const double a_tri = exp(-T / (R26 * C7));
    // not in the pedal: the VCA's level taken back at the loudest point the LFO reaches (FET most pinched)
    const double lfo_low = LFO_MEAN[k->wave & 3] + (LFO_MIN[k->wave & 3] - LFO_MEAN[k->wave & 3]) * ctl_ac(gz_speed_hz(k->speed), 0, 0);
    const double vg_min = ctl_dc(v_bias, rw_b, lfo_low * d, 0) + VD1;   // (the wipers' resistances only where they matter)
    const double vca_back = k->mode == GZR_MODE_VCA ? 1 / gz_vca_rel_at(vg_min, k->drive_db) : 1.0;

    for (int n = 0; n < frames; ++n) {
        // ---------------- LFO (shared)
        double vcmp = s->comp_hi ? TL_HI : TL_LO;
        double i_in = (v_sp - VOS_IC3A) / (R12 + rw_sp);              // into IC3A's summing node (at Vos)
        if (vcmp - VD2 > VOS_IC3A) i_in += (vcmp - VD2 - VOS_IC3A) / R11;
        s->ramp = sat(s->ramp - i_in / C6 * T, TL_HI, TL_LO);
        // IC3D switches where pin 12 crosses 0: the ramp stops at that threshold (the TL074 switches within a
        // microsecond, far inside a sample; without this the reset would overshoot by up to 0.7 V a sample)
        double thr = -vcmp * R15 / R16;
        if (!s->comp_hi && s->ramp > thr) { s->ramp = thr; s->comp_hi = 1; }
        else if (s->comp_hi && s->ramp < thr) { s->ramp = thr; s->comp_hi = 0; }
        s->led = s->ramp > 0.6;
        double w;                                                     // what drives the DEPTH pot
        switch (k->wave) {
        case GZR_WAVE_RISE: w = s->ramp; break;
        case GZR_WAVE_FALL: w = sat(-s->ramp, TL_HI, TL_LO); break;
        case GZR_WAVE_TRI: {
            double vth = (s->ramp * R17 + v_shp * R19) / (R17 + R19);
            double vc = gz_q2_collector(vth);
            double target = -(R26 / R24) * vc - (R26 / R18) * OST_CAL;
            s->tri = sat(target + (s->tri - target) * a_tri, TL_HI, TL_LO);
            w = s->tri;
            break;
        }
        default: {
            double sq = s->ramp < 0 ? TL_HI : TL_LO;
            w = sq * P_DEPTH / (R28 + P_DEPTH);
            break;
        }
        }
        if (k->wave != GZR_WAVE_TRI) {                                 // C7 follows the summing node's own work
            double vth = (s->ramp * R17 + v_shp * R19) / (R17 + R19);
            double target = -(R26 / R24) * gz_q2_collector(vth) - (R26 / R18) * OST_CAL;
            s->tri = sat(target + (s->tri - target) * a_tri, TL_HI, TL_LO);
        }
        s->lfo_out = w;
        // control network (forward Euler; its fastest pole is 0.24 ms, 10 samples)
        double vw = w * d;
        double iy = (vw - s->cy) / (R7 + rw_dp) + (s->cz - s->cy) / R6;
        double iz = (s->cy - s->cz) / R6 + (v_bias - s->cz) / (R8 + rw_b) + I_R5;
        s->cy += iy / C4 * T;
        s->cz += iz / C5 * T;
        double vgc = s->cz + VD1;

        // ---------------- audio, each side
        for (int c = 0; c < 2; ++c) {
            float* buf = c ? right : left;
            double x = buf[n];
            double vin = x * vfs;
            double vh = a_hp * (vin - s->hp_x1[c]) + b_hp * s->hp_y1[c];
            s->hp_x1[c] = vin; s->hp_y1[c] = vh;
            double vp = sat(11 * vh, R4558_HI, R4558_LO);
            double o;
            if (k->mode == GZR_MODE_VCA) {
                double vth = vp * R9 / (R4 + R9);
                double vx = solve_node(vth, R4 * R9 / (R4 + R9), vgc, c, s->vx[c]);
                s->vx[c] = vx;
                o = sat(-(R10 / R9) * vx, R4558_HI, R4558_LO);
                // the capacitors are out of circuit: they hold what they had
            } else {
                double s3 = s->s3[c], s2 = s->s2[c];
                double ieq = vp / R4 + s3 * (1 + G2 * R10) + s2;
                double vx = solve_node(ieq / g_lin, 1 / g_lin, vgc, c, s->vx[c]);
                double i3 = G3 * vx - s3;
                double oi = -R10 * i3;
                double v3, v2;
                o = sat(oi, R4558_HI, R4558_LO);
                if (o != oi) {                                        // the op amp is held: the loop opens
                    double ieqs = vp / R4 + q * s3 + q * G3 * o + G2 * o + s2;
                    vx = solve_node(ieqs / g_sat, 1 / g_sat, vgc, c, vx);
                    double vn = (G3 * vx - s3 + o / R10) / (G3 + 1 / R10);
                    v3 = vx - vn; v2 = vx - o;
                } else {
                    v3 = vx; v2 = vx - o;
                }
                s->s3[c] = 2 * G3 * v3 - s3;
                s->s2[c] = 2 * G2 * v2 - s2;
                s->vx[c] = vx;
            }
            // not in the pedal: polarity back (IC2B inverts), DC blocker, gain taken back, MIX, soft clipper
            double wet = -o;
            double yd = wet - s->dc_x1[c] + a_dc * s->dc_y1[c];
            s->dc_x1[c] = wet; s->dc_y1[c] = yd;
            double y = x * (1 - k->mix) + yd / vfs * k->comp * vca_back * k->mix;
            buf[n] = (float)out_clip(y);
        }
    }
}
