/*
 * mf102.h — circuit-derived emulation of the Moog Moogerfooger MF-102
 * Ring Modulator (PCB 11-330D, schematic dated 1-Nov-2002).
 *
 * Portable C99, float, no allocation, no libc beyond <math.h>.
 * One instance = one mono MF-102.
 *
 * Signal path modelled (schematic reference designators in brackets):
 *   AUDIO IN  -> input RC network        [C1 10n / R2 1M HPF, R1 10k / C2 470p LPF]
 *             -> DRIVE non-inverting amp [U1A TL072, P1 50k, R3 1.5k, C18 22u] + rail clipping
 *             -> level LED peak detector [U2D/Q1/C4/R7, U2A-C thresholds]
 *             -> wet attenuator          [C7 220n, R16 33k, RN3 680] -> OTA tanh input
 *             -> dry attenuator          [R12 68k, RN3 680]          -> OTA tanh input
 *   CARRIER   -> OTA integrator + Schmitt VCO [U7A/U7B, C10 4.7n (HI) / +C19 220n (LO)]
 *             -> buffer x2 [U10A] -> differential pair [U11A/U11B] (tanh: triangle -> "sine-like")
 *   RING MOD  -> 2 OTAs in anti-phase, Iabc steered by the carrier pair [U4A/U4B]
 *   MIX       -> degenerated PNP pair [U11C/U11D, R35/R37 470] splits one current between
 *                the ring-mod tail and the dry OTA [U5A]; outputs summed into R22 2.4k
 *   LFO       -> OTA integrator + Schmitt [U9A/U9B, C20 100n], TRI/SQUARE [S1]
 *             -> AMOUNT VCA [U5B, Q5] -> carrier exponential converter [U12C/U12D]
 *   RATE      -> exponential converter [U12A/U12B]
 *
 * Analog particularities that are modelled:
 *   - Drive stage soft rail clipping (TL072 on +/-9 V, slightly asymmetric).
 *   - tanh() input non-linearity of every OTA; the wet OTAs see ~2x more signal than the
 *     dry OTA (33k vs 68k into 680 ohm), so the wet path saturates first.
 *   - Carrier is a triangle rounded by a tanh pair ("sine-like", per the Moog manual).
 *   - Carrier bleed from residual CARRIER NULL (VR1) offset, audio bleed from residual
 *     PROG NULL (VR2) / OTA gain mismatch.
 *   - Mix crossfade law of a degenerated differential pair (not a linear pot crossfade).
 *   - Wet path is ~+6 dB hotter than dry at small signal, as in the circuit.
 *   - Schmitt-trigger switching delay compresses the top of the carrier range.
 *   - Slow random pitch drift of carrier and LFO (exp-converter temperature drift).
 *   - Finite slew of the LFO square; OTA rounding of the LFO triangle.
 *   - Small OTA hiss.
 */
#ifndef MF102_H
#define MF102_H

#ifdef __cplusplus
extern "C" {
#endif

/* Internal oversampling factor for the non-linear core (1 or 2). */
#ifndef MF102_OVERSAMPLE
#define MF102_OVERSAMPLE 2
#endif

typedef enum {
    MF102_DRIVE = 0,     /* 0..1  DRIVE pot (P1), gain 0 dB .. +30.7 dB              */
    MF102_MIX,           /* 0..1  MIX pot (P5): 0 = dry, 1 = ring-modulated          */
    MF102_FREQ,          /* 0..1  FREQUENCY pot (P4), exponential                    */
    MF102_RANGE,         /* 0 = LO (0.6-80 Hz), 1 = HI (30 Hz-4 kHz)  [S2]           */
    MF102_RATE,          /* 0..1  LFO RATE pot (P3), 0.1 .. 25 Hz, exponential        */
    MF102_AMOUNT,        /* 0..1  LFO AMOUNT pot (P2), up to 3 octaves peak-to-peak   */
    MF102_LFO_WAVE,      /* 0 = "sine" (rounded triangle), 1 = square  [S1]           */
    MF102_BYPASS,        /* 0 = effect, 1 = bypass (STOMP)                            */
    MF102_OUTPUT,        /* 0..1  output trim, 0.5 = 0 dB (dry unity), 1 = +6 dB      */
    /* "Analog" calibration — defaults model a well-trimmed unit; raise for an old one */
    MF102_CARRIER_NULL,  /* 0..1  residual VR1 offset 0..0.5 mV, default 0.04 */
    MF102_AUDIO_NULL,    /* 0..1  residual VR2 / OTA mismatch, 0 = perfect, def 0.1  */
    MF102_DRIFT,         /* 0..1  oscillator drift amount, default 0.3                */
    MF102_NOISE,         /* 0..1  OTA hiss amount, default 0.5                        */
    MF102_NUM_PARAMS
} mf102_param;

typedef struct {
    /* config */
    float fs, fso, inv_fso;
    /* parameters: target and smoothed */
    float p[MF102_NUM_PARAMS];
    float s_drive, s_mix, s_freq, s_rate, s_amount, s_out, s_byp;
    float smooth_k;
    /* input network (state at oversampled rate) */
    float hp_in_x1, hp_in_y1, hp_in_a;   /* C1/R2 HPF                         */
    float lp_in_s, lp_in_g;              /* R1/C2 LPF (TPT)                    */
    float hp_dr_x1, hp_dr_y1, hp_dr_a;   /* C18/R3 HPF inside the drive gain   */
    float hp_wet_x1, hp_wet_y1, hp_wet_a;/* C7/(R16+RN3A) HPF                 */
    float dc_x1, dc_y1, dc_a;            /* output DC blocker (base rate)      */
    /* level LED */
    float peak, peak_rel;
    /* oscillators */
    float c_phase, l_phase;
    float l_sq;                          /* slewed LFO square                  */
    float l_sq_k;
    float lfo_now;                       /* last LFO value (-1..1) for LED     */
    float drift_c, drift_l;
    unsigned int rng;
    /* oversampling filters (2x, 47-tap halfband FIR, polyphase) */
    float up_line[24];                   /* last 24 input samples, [0] = newest */
    float dn_line[48];                   /* last 48 oversampled samples         */
} mf102_t;

void  mf102_init(mf102_t *m, float sample_rate);
void  mf102_set(mf102_t *m, mf102_param id, float value);
float mf102_get(const mf102_t *m, mf102_param id);
/* Jump all smoothed controls to their targets (call after setting a preset). */
void  mf102_snap(mf102_t *m);

/*
 * Process n mono samples. in/out may alias.
 * carrier_in : optional external carrier (AUX CARRIER INPUT), NULL = internal oscillator.
 *              Full scale +/-1.0 = +/-5 V.
 * carrier_out: optional CARRIER OUTPUT jack (triangle, +/-1.0), may be NULL.
 * lfo_out    : optional LFO OUT jack (-1..1), may be NULL.
 */
void mf102_process(mf102_t *m, const float *in, float *out, int n,
                   const float *carrier_in, float *carrier_out, float *lfo_out);

/* LEVEL LED: 0 = off, 1 = green, 2 = amber (green+red), 3 = red. */
int   mf102_level_led(const mf102_t *m);
/* LFO LED: -1..1 (red / green bicolour LED driven by the LFO). */
float mf102_lfo_led(const mf102_t *m);
/* Current carrier frequency in Hz (for display). */
float mf102_carrier_hz(const mf102_t *m);
float mf102_lfo_hz(const mf102_t *m);

#ifdef __cplusplus
}
#endif
#endif
