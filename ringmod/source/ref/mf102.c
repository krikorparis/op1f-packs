/*
 * mf102.c — Moog MF-102 Ring Modulator emulation. See mf102.h for the overview.
 *
 * Component values come from the Moog schematic "MOOGERFOOGER RING MODULATOR
 * PCB 11-330D". Where the schematic does not fix a value (pot tapers, oscillator
 * peak amplitudes), the assumption is marked "ASSUMPTION" and is listed in README.md.
 */
#include "mf102.h"
#include <math.h>
#include <string.h>

/* ---------------------------------------------------------------- constants */
#define VT2        0.0517f      /* 2*kT/q at ~27 C: LM13600 OTA input scale (V)        */
#define VFS        1.75f        /* ASSUMPTION: digital 1.0 = 1.75 V peak (~ +4 dBm,
                                   top of the MF-102 input range -16..+4 dBm)          */
#define R_DRIVE    50000.0f     /* P1                                                   */
#define R3         1500.0f      /* R3                                                   */
#define RAIL_POS   7.6f         /* TL072 on +/-9 V, output swing (typ.)                 */
#define RAIL_NEG   7.3f
#define RAIL_KNEE  0.8f
#define ATT_WET    (680.0f / (33000.0f + 680.0f))   /* R16 / RN3A                     */
#define ATT_DRY    (680.0f / (68000.0f + 680.0f))   /* R12 / RN3C                     */
#define MIX_DIV    (6800.0f / (68000.0f + 6800.0f)) /* R39 / R38                      */
#define MIX_RE_I   0.20f        /* R35/R37 470 ohm x ~0.43 mA tail (RN5C 10k from +5) */
#define VT         0.02585f
#define CAR_K      1.40f        /* ASSUMPTION: triangle peak at the U11 pair, in units
                                   of 2Vt; chosen for the lowest THD ("sine-like")     */
#define LFO_K      1.40f        /* ASSUMPTION: U5B OTA rounding of the LFO triangle     */
#define T_SCHMITT  1.5e-6f      /* ASSUMPTION: Schmitt switching delay per edge         */
#define LFO_OCT_PP 3.0f         /* "up to three octaves" of carrier sweep (peak-peak)   */
#define TWO_PI     6.283185307f

#if MF102_OVERSAMPLE == 2
/* halfband FIR (47 taps, 67 dB stop) — even-index side taps, h[0],h[2],..,h[22] */
static const float HB[12] = {
    -6.1663861913e-04f, 1.2438004106e-03f, -2.4153267991e-03f, 4.2343915711e-03f,
    -6.9217143114e-03f, 1.0785831258e-02f, -1.6281407774e-02f, 2.4215918691e-02f,
    -3.6261480294e-02f, 5.6777761739e-02f, -1.0184426272e-01f, 3.1686903441e-01f };
#endif

/* ---------------------------------------------------------------- helpers */
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }

/* Pade 7/6 tanh, |err| < 2e-5 for |x| < 4.97 */
static inline float ftanh(float x) {
    if (x > 4.97f) return 0.99990f;
    if (x < -4.97f) return -0.99990f;
    float x2 = x * x;
    return x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2))) /
               (135135.0f + x2 * (62370.0f + x2 * (3150.0f + 28.0f * x2)));
}

/* op-amp output: linear until RAIL-KNEE, then exponential approach to the rail */
static inline float rail_clip(float v) {
    float tp = RAIL_POS - RAIL_KNEE, tn = RAIL_NEG - RAIL_KNEE;
    if (v > tp)  return RAIL_POS - RAIL_KNEE * expf(-(v - tp) / RAIL_KNEE);
    if (v < -tn) return -RAIL_NEG + RAIL_KNEE * expf((v + tn) / RAIL_KNEE);
    return v;
}

/* one-pole high-pass coefficient (bilinear-ish, exact pole) */
static float hp_coef(float fc, float fs) { return expf(-TWO_PI * fc / fs); }

static inline float hp_run(float x, float *x1, float *y1, float a) {
    float y = a * (*y1 + x - *x1);
    *x1 = x; *y1 = y;
    return y;
}

static unsigned int lcg(unsigned int *s) { *s = *s * 1664525u + 1013904223u; return *s; }
static float frand(unsigned int *s) { return (float)(lcg(s) >> 8) * (1.0f / 8388608.0f) - 1.0f; }

/* audio-taper (A) pot: ~10 % resistance at mid-travel */
static float taper_a(float p) { return (powf(10.0f, 2.0f * p) - 1.0f) / 99.0f; }

/* Mix pair U11C/U11D: fraction of the current going to the ring-mod tail. Solves
 *   dV = Vt*ln(f/(1-f)) + Re*I*(2f-1)  for f, dV = base(U11C) - base(U11D).        */
static float mix_fraction(float mix) {
    float dv = (-5.0f + 10.0f * mix) * MIX_DIV;
    float lo = 1e-6f, hi = 1.0f - 1e-6f;
    for (int i = 0; i < 40; i++) {
        float f = 0.5f * (lo + hi);
        float g = VT * logf(f / (1.0f - f)) + MIX_RE_I * (2.0f * f - 1.0f);
        if (g < dv) lo = f; else hi = f;
    }
    float f = 0.5f * (lo + hi);
    /* pots/semis never steer 100 %: leave the real residual, ~ -70 dB */
    return clampf(f, 3e-4f, 1.0f - 3e-4f);
}

/* ---------------------------------------------------------------- API */
void mf102_init(mf102_t *m, float fs) {
    memset(m, 0, sizeof *m);
    m->fs = fs;
    m->fso = fs * (float)MF102_OVERSAMPLE;
    m->inv_fso = 1.0f / m->fso;
    m->rng = 0x6d663130u;

    m->p[MF102_DRIVE] = 0.3f;
    m->p[MF102_MIX] = 1.0f;
    m->p[MF102_FREQ] = 0.5f;
    m->p[MF102_RANGE] = 1.0f;
    m->p[MF102_RATE] = 0.5f;
    m->p[MF102_AMOUNT] = 0.0f;
    m->p[MF102_LFO_WAVE] = 0.0f;
    m->p[MF102_BYPASS] = 0.0f;
    m->p[MF102_OUTPUT] = 0.5f;
    m->p[MF102_CARRIER_NULL] = 0.04f;
    m->p[MF102_AUDIO_NULL] = 0.1f;
    m->p[MF102_DRIFT] = 0.3f;
    m->p[MF102_NOISE] = 0.5f;

    m->s_drive = m->p[MF102_DRIVE];
    m->s_mix = mix_fraction(m->p[MF102_MIX]);
    m->s_freq = m->p[MF102_FREQ];
    m->s_rate = m->p[MF102_RATE];
    m->s_amount = m->p[MF102_AMOUNT];
    m->s_out = m->p[MF102_OUTPUT];
    m->s_byp = 0.0f;
    m->smooth_k = 1.0f - expf(-1.0f / (0.010f * fs));      /* 10 ms pot smoothing */

    m->hp_in_a  = hp_coef(1.0f / (TWO_PI * 1e6f * 10e-9f), m->fso);       /* C1/R2  15.9 Hz */
    m->lp_in_g  = tanf(3.14159265f * fminf(1.0f / (TWO_PI * 10e3f * 470e-12f),
                                           0.45f * m->fso) / m->fso);     /* R1/C2 33.9 kHz */
    m->hp_dr_a  = hp_coef(1.0f / (TWO_PI * R3 * 22e-6f), m->fso);         /* C18/R3 4.8 Hz  */
    m->hp_wet_a = hp_coef(1.0f / (TWO_PI * 33680.0f * 220e-9f), m->fso);  /* C7     21.5 Hz */
    m->dc_a     = hp_coef(3.0f, fs);
    m->peak_rel = expf(-1.0f / (4700.0f * 100e-6f * fs));                 /* R7*C4 = 0.47 s */
    m->l_sq_k   = 1.0f - expf(-1.0f / (0.0003f * m->fso));
    m->c_phase = 0.25f;
    m->l_phase = 0.25f;
}

void mf102_set(mf102_t *m, mf102_param id, float v) {
    if ((int)id < 0 || id >= MF102_NUM_PARAMS) return;
    m->p[id] = clampf(v, 0.0f, 1.0f);
}

float mf102_get(const mf102_t *m, mf102_param id) {
    return ((int)id >= 0 && id < MF102_NUM_PARAMS) ? m->p[id] : 0.0f;
}

void mf102_snap(mf102_t *m) {
    m->s_drive = m->p[MF102_DRIVE];
    m->s_mix = mix_fraction(m->p[MF102_MIX]);
    m->s_freq = m->p[MF102_FREQ];
    m->s_rate = m->p[MF102_RATE];
    m->s_amount = m->p[MF102_AMOUNT];
    m->s_out = m->p[MF102_OUTPUT];
    m->s_byp = m->p[MF102_BYPASS] >= 0.5f ? 1.0f : 0.0f;
}

static float carrier_base_hz(const mf102_t *m, float freq) {
    float lo = m->p[MF102_RANGE] < 0.5f ? 0.6f : 30.0f;
    float hi = m->p[MF102_RANGE] < 0.5f ? 80.0f : 4000.0f;
    return lo * powf(hi / lo, freq);
}

float mf102_carrier_hz(const mf102_t *m) {
    float f = carrier_base_hz(m, m->s_freq) *
              exp2f(0.5f * LFO_OCT_PP * m->s_amount * m->lfo_now) * (1.0f + m->drift_c);
    return 1.0f / (1.0f / f + 2.0f * T_SCHMITT);
}

float mf102_lfo_hz(const mf102_t *m) {
    return 0.1f * powf(250.0f, m->s_rate) * (1.0f + m->drift_l);
}

int mf102_level_led(const mf102_t *m) {
    /* ladder R11 6.8k / R10 2.2k / R9 2.2k / R8 220 from +5 V */
    if (m->peak > 2.02f) return 3;
    if (m->peak > 1.06f) return 2;
    if (m->peak > 0.096f) return 1;
    return 0;
}

float mf102_lfo_led(const mf102_t *m) { return m->lfo_now; }

/* ---------------------------------------------------------------- core */
/* One sample of the analog circuit at the oversampled rate.
 * x : input (digital units), car_ext : external carrier or NAN, tri : internal triangle,
 * f : fraction of the mix current sent to the ring-mod tail (U11D).
 * Returns the normalised output (dry small-signal gain = 1).                        */
static inline float core(mf102_t *m, float x, float tri, float car_ext, int use_ext,
                         float f, float drive_gain, float *vd_out) {
    /* input network */
    float v = x * VFS;
    v = hp_run(v, &m->hp_in_x1, &m->hp_in_y1, m->hp_in_a);
    {   /* TPT one-pole low-pass R1/C2 */
        float G = m->lp_in_g / (1.0f + m->lp_in_g);
        float vv = G * (v - m->lp_in_s);
        float y = vv + m->lp_in_s;
        m->lp_in_s = y + vv;
        v = y;
    }
    /* DRIVE: U1A non-inverting, gain 1 + P1 / (R3 + 1/sC18), then rails */
    float vd = v + drive_gain * hp_run(v, &m->hp_dr_x1, &m->hp_dr_y1, m->hp_dr_a);
    vd = rail_clip(vd);
    *vd_out = vd;

    /* OTA inputs */
    float noff = m->p[MF102_CARRIER_NULL] * 0.5e-3f;          /* residual VR1 offset (V) */
    float vw = hp_run(vd, &m->hp_wet_x1, &m->hp_wet_y1, m->hp_wet_a) * ATT_WET - noff;
    float tw = ftanh(vw * (1.0f / VT2));                      /* U4A/U4B                 */
    float td = ftanh(vd * (ATT_DRY / VT2));                   /* U5A                     */

    /* carrier differential pair U11A/U11B */
    float cc = use_ext ? car_ext * (CAR_K / 0.5f) : CAR_K * tri;
    float tc = ftanh(cc);

    /* ring: IB*(1+e)*tanh(xw) - IA*(1-e)*tanh(xw),  IA,IB = f(1 -/+ tanh(cc))/2 */
    float e = 0.01f * m->p[MF102_AUDIO_NULL];
    float ring = f * tw * (e - tc);
    float dry = (1.0f - f) * td;
    float hiss = m->p[MF102_NOISE] * 4.0e-5f * frand(&m->rng);

    return (ring + dry + hiss) * (VT2 / (ATT_DRY * VFS));
}

void mf102_process(mf102_t *m, const float *in, float *out, int n,
                   const float *carrier_in, float *carrier_out, float *lfo_out) {
    const float k = m->smooth_k;
    const float f_target = mix_fraction(m->p[MF102_MIX]);
    const float kb = 1.0f - expf(-1.0f / (0.003f * m->fs));
    const float kd = 1.0f / (2.0f * m->fs);                   /* drift corner ~0.08 Hz */
    const float sd_c = 0.004f * m->p[MF102_DRIFT] / sqrtf(kd * 0.5f);
    const float sd_l = 0.010f * m->p[MF102_DRIFT] / sqrtf(kd * 0.5f);
    const float lfo_norm = 1.0f / ftanh(LFO_K);
    const int use_ext = carrier_in != 0;

    for (int i = 0; i < n; i++) {
        float x = in[i];

        /* pots */
        m->s_drive  += k * (m->p[MF102_DRIVE]  - m->s_drive);
        m->s_freq   += k * (m->p[MF102_FREQ]   - m->s_freq);
        m->s_rate   += k * (m->p[MF102_RATE]   - m->s_rate);
        m->s_amount += k * (m->p[MF102_AMOUNT] - m->s_amount);
        m->s_out    += k * (m->p[MF102_OUTPUT] - m->s_out);
        m->s_mix    += k * (f_target           - m->s_mix);
        m->s_byp    += kb * ((m->p[MF102_BYPASS] >= 0.5f ? 1.0f : 0.0f) - m->s_byp);

        /* drift (low-passed noise, Ornstein-Uhlenbeck) */
        m->drift_c += kd * (sd_c * frand(&m->rng) - m->drift_c);
        m->drift_l += kd * (sd_l * frand(&m->rng) - m->drift_l);

        /* LFO (base rate) */
        float lf = mf102_lfo_hz(m);
        m->l_phase += lf / m->fs;
        if (m->l_phase >= 1.0f) m->l_phase -= 1.0f;
        float ltri = 1.0f - 4.0f * fabsf(m->l_phase - 0.5f);
        float sq_t = m->l_phase < 0.5f ? -1.0f : 1.0f;
        float lfo;
        if (m->p[MF102_LFO_WAVE] >= 0.5f) {
            m->l_sq += m->l_sq_k * (float)MF102_OVERSAMPLE * (sq_t - m->l_sq);
            lfo = m->l_sq;
        } else {
            lfo = ftanh(LFO_K * ltri) * lfo_norm;
            m->l_sq = sq_t;
        }
        m->lfo_now = lfo;
        if (lfo_out) lfo_out[i] = lfo;

        /* carrier frequency */
        float cf = mf102_carrier_hz(m);
        float dph = cf * m->inv_fso;
        float drive_gain = R_DRIVE * taper_a(m->s_drive) / R3;
        float ext = use_ext ? carrier_in[i] : 0.0f;
        float vd = 0.0f, y;

#if MF102_OVERSAMPLE == 2
        memmove(m->up_line + 1, m->up_line, 23 * sizeof(float));
        m->up_line[0] = x;
        float u0 = 0.0f;
        for (int j = 0; j < 12; j++)
            u0 += HB[j] * (m->up_line[j] + m->up_line[23 - j]);
        u0 *= 2.0f;
        float u1 = m->up_line[11];
        float us[2] = { u0, u1 };
        for (int s = 0; s < 2; s++) {
            m->c_phase += dph;
            if (m->c_phase >= 1.0f) m->c_phase -= 1.0f;
            float tri = 1.0f - 4.0f * fabsf(m->c_phase - 0.5f);
            float v = core(m, us[s], tri, ext, use_ext, m->s_mix, drive_gain, &vd);
            memmove(m->dn_line + 1, m->dn_line, 47 * sizeof(float));
            m->dn_line[0] = v;
            if (s == 0 && carrier_out) carrier_out[i] = tri;
        }
        y = 0.5f * m->dn_line[23];
        for (int j = 0; j < 12; j++)
            y += HB[j] * (m->dn_line[2 * j] + m->dn_line[46 - 2 * j]);
        float xdry = m->up_line[23];               /* same 23-sample latency for bypass */
#else
        m->c_phase += dph;
        if (m->c_phase >= 1.0f) m->c_phase -= 1.0f;
        float tri = 1.0f - 4.0f * fabsf(m->c_phase - 0.5f);
        y = core(m, x, tri, ext, use_ext, m->s_mix, drive_gain, &vd);
        if (carrier_out) carrier_out[i] = tri;
        float xdry = x;
#endif
        /* LEVEL LED peak detector (Q1 / C4 / R7) */
        float a = fabsf(vd);
        if (a > m->peak) m->peak += 0.3f * (a - m->peak);
        else m->peak *= m->peak_rel;

        /* output: DC block, trim, gentle safety limiter above 0.9 FS */
        y = hp_run(y, &m->dc_x1, &m->dc_y1, m->dc_a) * (2.0f * m->s_out);
        float ay = fabsf(y);
        if (ay > 0.9f) y = (y > 0 ? 1.0f : -1.0f) * (0.9f + 0.1f * ftanh((ay - 0.9f) * 10.0f));
        out[i] = m->s_byp * xdry + (1.0f - m->s_byp) * y;
    }
}
