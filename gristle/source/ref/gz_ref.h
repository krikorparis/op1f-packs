// gz_ref.h: the Gristleizer (Pedal Parts / FuzzDog PCB of 2016, after R. Gwinn's "Guitar Effects Pedal",
// Practical Electronics, July 1975), as a floating-point reference model. Stereo: one LFO, two audio paths.
// This is the "truth" the fixed-point pack DSP (pack/gristle/gristle_dsp.h) is checked against. Not for the OP-1.
//
// Stage by stage (part numbers of the Pedal Parts schematic):
//   input     C1 100n, R1 47k high-pass (33.9 Hz)
//   preamp    IC2A (4558) non-inverting, gain 1 + R2/R3 = 11, clips at its rails
//   VCA/VCF   R4 10k into node X; Q1 (2N3819) from X to ground is the voltage-controlled resistor.
//             SW2 VCA: X -> R9 47k -> IC2B (inverting, R10 470k): gain -10 x X.
//             SW2 VCF: X -> C3 6n8 -> IC2B's input, X -> C2 6n8 -> IC2B's output, R10 470k feedback: a multiple
//             feedback band-pass whose shunt resistor is the FET (centre 341 Hz with the FET off, gain -23.5 at the
//             centre, whatever the centre).
//   FET gate  R5 1M from +9 V, D1 (1N4148) to the control node: gate = control + 0.37 V, held at most 0.50 V above
//             the source by the gate-source junction (8.6 uA through R5), and at most 0.50 V above the drain by the
//             gate-drain junction: on a negative drain swing the gate follows the drain and the channel opens.
//   control   BIAS (100kB, +9 V .. -9 V) via R8 100k; LFO from DEPTH (10kB) via R7 47k, C4 10n, R6 47k; C5 100n on the
//             control node.
//   LFO       IC3A integrator (R12 56k, C6 470n) fed from SPEED (10kA, 0 .. -9 V); IC3D Schmitt trigger (R15 10k,
//             R16 18k) resets it through D2 and R11 470R: a rising ramp of about -4.2 .. +3.8 V, 0.0 (offset drift
//             only) to 38 Hz. Q3 lights the rate LED above +0.6 V.
//             S1 (4 positions): 1 rising ramp; 2 falling ramp (IC3C, gain -1); 3 triangle: Q2 (2N3906, R17/R19 base,
//             R20 18k emitter, R23 27k collector) folds the ramp, IC3C sums its collector (R24 47k) and OST (R18 180k)
//             with R26 180k || C7 2n2; 4 square: IC3C as a comparator, through R28 47k into the DEPTH pot.
//   supply    9 V in, -9 V from the ICL7660S: about -8.3 V under the circuit's 12 mA (its 60 ohm output resistance),
//             so every op amp clips lower on its negative side.
// Not in the pedal: two audio paths (stereo), the input scaling (DRIVE), the gain taken back (compensation), MIX, the
// output DC blocker and the output soft clipper.
#ifndef GZ_REF_H
#define GZ_REF_H

#ifdef __cplusplus
extern "C" {
#endif

enum { GZR_WAVE_RISE = 0, GZR_WAVE_FALL = 1, GZR_WAVE_TRI = 2, GZR_WAVE_SQUARE = 3 };
enum { GZR_MODE_VCA = 0, GZR_MODE_VCF = 1 };

typedef struct {
    // the knobs, 0..1 as rotations (clockwise = 1), as on the pedal
    double speed, depth, bias;
    double shape;     // the SHAPE trimmer (0..1); GZ_SHAPE_CAL is the factory setting this model calibrates
    int wave, mode;
    // not in the pedal
    double drive_db;  // input scaling: 1.0 full scale = GZ_VFS_NOMINAL volts x 10^(drive_db / 20)
    double mix;       // 0 dry .. 1 wet
    double comp;      // the wet gain taken back (linear), set by the caller (gz_comp_of)
    int mismatch;     // 1: the right FET differs from the left by a few per cent (two real parts)
} GzRefKnobs;

typedef struct {
    // audio path, one per side
    double hp_x1[2], hp_y1[2];      // C1/R1
    double s3[2], s2[2];             // VCF capacitor histories (trapezoidal), in amperes
    double vx[2];                    // last node X (for the Newton guess)
    double dc_x1[2], dc_y1[2];       // output DC blocker
    // LFO, shared
    double ramp, comp_hi;            // IC3A output; IC3D output is high (1) or low (0)
    double tri;                      // IC3C output in the triangle position (C7)
    double cy, cz;                   // control network: C4 and C5 voltages
    double lfo_out;                  // what drives the DEPTH pot
    int led;
    int started;
} GzRefState;

#define GZ_FS 44100.0
#define GZ_VFS_NOMINAL 0.25          // volts at full scale with DRIVE 0 dB
#define GZ_SHAPE_CAL 0.5556
// The pack's knobs against the pedal (shared by the pack's tables and the tests):
//   BIAS 0..1000 turns the pot from GZ_BIAS_FROM to fully clockwise: below 0.35 the FET is held fully open even with
//   DEPTH full (the gate-source junction clamps it), so that part of the pot does nothing.
//   DRIVE 0..100: -24 .. +24 dB around GZ_VFS_NOMINAL.
#define GZ_BIAS_FROM 0.35
// The take-back's calibration level, peaks as a fraction of full scale (v0.1.1; v0.1 used 0.25 = -12 dBFS for both):
// at high DRIVE the pedal compresses, so a signal hotter than this comes out under the dry level and a quieter one
// over it. Chosen from the level sweep (inputs -18 .. 0 dBFS peaks, DRIVE 0..100; see PROGRESS.md, 2026-12-14 v0.1.1):
#ifndef GZ_REF_FS_VCA
#define GZ_REF_FS_VCA 0.5             // VCA: -6 dBFS peaks
#endif
#ifndef GZ_REF_FS_VCF
#define GZ_REF_FS_VCF 0.7             // VCF: -3 dBFS peaks
#endif
#define GZ_DRIVE_DB(d) (((d) - 50) * 0.48)          // (v0.1.2: GZ_SHAPE_CAL 0.5556 is v0.1's "no step"; measured, the step
                                                    // vanishes at 0.533 at a slow rate: see pack/gristle/README.md)

void gz_ref_start(GzRefState* s);
// One block of stereo float audio in place (-1..1 full scale).
void gz_ref_block(GzRefState* s, const GzRefKnobs* k, float* left, float* right, int frames);

// What the pieces do, for tests and for the table generator.
double gz_fet_id(double vx, double vgc, int side);        // drain current (A), gate control vgc (V), side 0/1
double gz_q2_collector(double vth);                         // Q2's collector against its base Thevenin voltage
double gz_vca_node(double vth, double vgc, int side);       // node X in VCA mode (memoryless)
double gz_vca_rel(double vgc);                              // VCA small-signal gain against the FET off
double gz_vca_rel_at(double vgc, double drive_db);          // the same for the take-back's level at that DRIVE
double gz_speed_hz(double speed);                           // the LFO's rate in Hz for a SPEED rotation
double gz_bias_volts(double bias);                          // BIAS wiper volts
double gz_taper_a(double x);                                // 10kA audio taper: wiper fraction for rotation x
extern const double GZ_VPOS, GZ_VNEG;

#ifdef __cplusplus
}
#endif
#endif
