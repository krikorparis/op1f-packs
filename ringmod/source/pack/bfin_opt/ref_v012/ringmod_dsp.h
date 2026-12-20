// ringmod_dsp.h: the MF-102 ring modulator's sound, in fixed point, for the audio thread. Stereo (v0.3).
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
//             "sine-like" carrier (drive 1.4). The Schmitt delay pulls the top of the range down a little. The pair
//             steers the two wet OTAs' currents in opposite directions: out = tail x tanh(audio) x tanh(carrier).
//             AUX CARRIER IN replaces the triangle at the pair's input (0.5 full scale = the internal swing)
//   MIX       U11C/U11D, a PNP pair with 470 ohm emitter resistors, shares one current between the ring-mod tail and
//             the dry OTA: a current-steering crossfade (table RM_MIX)
//   LFO       U9A/U9B triangle and square, 0.1-25 Hz; "sine" is the triangle rounded by the U5B OTA; AMOUNT sweeps the
//             carrier up to 3 octaves (+/-1.5)
//   leaks     residual CARRIER NULL (VR1) offset: carrier bleed; residual PROG NULL (VR2): audio bleed
//   drift     a slow random walk of both exponential converters
//
// v0.11 (Krikor 2026-12-15): the LFO may be locked to the unit's tempo (RmClock, rm_lock_block; a port of the
// Gristleizer v0.1.4's lock): its phase then follows a count of samples through the division's cycle, and NOTES sets
// it back to the cycle's start at each note begun.
//
// Not in the hardware (v0.3): two channels, the right carrier OFFSET from the left by 0-90 degrees (v0.8; 0-180 before), and a fixed
// soft clipper at the output (linear up to 0.9 full scale, then a tanh knee that never reaches full scale).
//
// How the work is shared between the channels (the cost of stereo):
//   once a block    drift, LFO, the carrier's phase step and its ramp, the ramps' steps        shared
//   carrier pass    one table lookup a frame (two with an offset), into tc[2][64] in the state   shared
//   channel pass    filters, DRIVE, OTAs, MIX, DC blocker, clipper                              per channel
//   When both sides hold the same audio and the carrier is the same on both (no offset, internal carrier), the
//   channel pass runs once and the result is copied: a mono source costs about what v0.2 cost.
//
// Units: volts in Q16 (65536 = 1 V); tanh arguments in Q12; gains and tanh outputs in Q15. One instance per place
// lives in the effect's working memory (RmState). No float, no division other than by a power of two, no 64-bit
// product, no branch on the signal in the inner loops other than the clipping tests.
#ifndef RINGMOD_DSP_H
#define RINGMOD_DSP_H

#include "ringmod_tables.h"
#if defined(__bfin__) && defined(RM_ASM)
#include "ringmod_chan_bfin.h"                           // v0.12: RM_KSTREAM and the routines (top-level asm): ringmod.cpp only
extern "C" void rm_chan_bfin(const struct RmChanArgs* a);
extern "C" unsigned rm_udiv_bfin(unsigned n, unsigned d, int sh);
extern "C" void rm_car_bfin(struct RmCarArgs* a);
#endif

typedef unsigned int rm_u32;

enum { RM_FRAMES = 64, RM_MAGIC = 0x4d463132,           // "MF12" (v0.12: tc became tu, RM_AUDIO_LEAK - carrier)
       RM_SNAP_BLOCKS = 256 };                           // 0.37 s of the same audio on both sides: the right follows the left

struct RmChan {
    int in_x1, in_y1;          // input high-pass, volts Q16
    int wet_x1, wet_y1;        // wet high-pass
    int dc_x1, dc_y1;          // output DC blocker, Q15
};

struct RmState {
    rm_u32 magic;
    RmChan ch[2];
    rm_u32 c_phase, l_phase;   // carrier and LFO phases, 2^32 a cycle
    rm_u32 c_inc;              // the carrier's phase step at the end of the last block
    rm_u32 offset;             // the right carrier's phase offset at the end of the last block
    int drift_c, drift_l;      // octaves Q16
    rm_u32 rng;
    int mix_f;                 // share of the current for the ring, Q15, at the end of the last block
    int drive_g;               // drive gain Q8
    int comp_c;                // v0.7: the drive's gain taken back before the output clipper, Q14
    int peak;                  // volts Q16, the LEVEL LED's peak detector (both channels)
    int hit;                   // v0.9: the drive stage's peak in the last block alone, volts Q16 (the page's lightning)
    int lfo;                   // the LFO's value at the last block, Q15 (the LFO LED)
    rm_u32 same;               // blocks in a row with the same audio and carrier on both sides
    // v0.11: the clock lock (lk_on 0 while the LFO runs free)
    rm_u32 lk_on, lk_key;      // locked in the last block; the division and group the cycle was worked out for
    rm_u32 lk_period;          // the tempo it was worked out for (a 96th of a beat, samples x 2^18)
    rm_u32 lk_n, lk_ph;        // the cycle and the place in it, samples Q8 (lk_ph < lk_n)
    rm_u32 lk_notes;           // the notes begun, as last seen (NOTES)
    int lk_div;                // the division that plays (a slower one when the LFO cannot reach it), -1 free
    int tu[2][RM_FRAMES];      // the carrier pass's output, left and right: RM_AUDIO_LEAK - tanh(carrier), Q15 (v0.12:
                               // the leak taken in the carrier pass, once for both sides; v0.11 kept tanh(carrier))
    // v0.12: which of the assembly's loops the next block takes (the sound is the same either way, only its cost)
    rm_u32 rails;              // samples the last block took past the rails (the assembly counts them)
    rm_u32 rail_n;             // samples the assembly ran in the last block
    rm_u32 hot;                // 1: the last block ran the loop with the rails inline (DRIVE clipping most samples)
};

// The knob values and the more values, in the effect's own numbers.
//   freq 0..8000 (v0.8: eight steps for each of v0.7's 0..1000, about a cent each), mix 0..100, rate 0..1000,
//   amount 0..100, drive 0..100, range 0/1 (LO/HI), wave 0/1 (sine/square), offset 0..100 (v0.8: 0..90 degrees, a
//   quarter of a cycle at most; v0.3-v0.7 went to half a cycle, which cancels in a mono sum), external: 1 when `ext`
//   carries the carrier
struct RmValues { int freq, mix, rate, amount, drive, range, wave, offset; };
enum { RM_FREQ_TOP = 8000, RM_FREQ_FINE = 3, RM_OFFSET_TOP = 100 };   // 8000 >> 3 = v0.7's 1000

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

// The internal carrier after its pair, tanh(1.4 x triangle), Q15, from the phase: one lookup.
static inline int rm_carrier(rm_u32 phase) {
    int i = (int)(phase >> 23), f = (int)((phase >> 15) & 255u);
    int t0 = RM_CARRIER[i], t1 = RM_CARRIER[i + 1];
    return t0 + (((t1 - t0) * f) >> 8);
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

// Field by field: a struct copy may become a call to memcpy, which a pack cannot make (it links no C library).
static inline void rm_copy_chan(RmChan* to, const RmChan* from) {
    to->in_x1 = from->in_x1; to->in_y1 = from->in_y1; to->wet_x1 = from->wet_x1; to->wet_y1 = from->wet_y1;
    to->dc_x1 = from->dc_x1; to->dc_y1 = from->dc_y1;
}

static inline rm_u32 rm_offset_of(const RmValues* v) { return (rm_u32)rm_clamp(v->offset, 0, RM_OFFSET_TOP) * (rm_u32)RM_OFFSET_STEP; }

static inline void rm_start(RmState* s, const RmValues* v) {
    s->magic = RM_MAGIC;
    for (int c = 0; c < 2; ++c) {
        RmChan* ch = &s->ch[c];
        ch->in_x1 = ch->in_y1 = ch->wet_x1 = ch->wet_y1 = ch->dc_x1 = ch->dc_y1 = 0;
    }
    s->c_phase = 0x40000000u;                    // the carrier starts at 0, rising
    s->l_phase = 0x40000000u;
    s->c_inc = 0;
    s->offset = rm_offset_of(v);
    s->drift_c = s->drift_l = 0;
    s->rng = 0x6d663130u;
    s->mix_f = RM_MIX[rm_clamp(v->mix, 0, 100)];
    s->drive_g = RM_DRIVE[rm_clamp(v->drive, 0, 100)];
    s->comp_c = RM_COMP[rm_clamp(v->drive, 0, 100)];
    s->peak = 0;
    s->hit = 0;
    s->lfo = 0;
    s->same = RM_SNAP_BLOCKS;                    // both channels start equal
    s->lk_on = 0; s->lk_key = 0; s->lk_period = 0; s->lk_n = 0; s->lk_ph = 0; s->lk_notes = 0; s->lk_div = -1;
    s->rails = 0; s->rail_n = 0; s->hot = 0;
}

// ---------------------------------------------------------------- v0.11: the LFO locked to the unit's tempo
// (Krikor 2026-12-15; the Gristleizer v0.1.4's lock, ported). A click of the blue knob locks it; LFO RATE's turns are
// then divisions, slow to fast: 1 bar (4 beats), 1/2, 1/4, 1/8, 1/16, 1/32, 1/64; each in three groups, normal, dotted
// (x 3/2) and triplet (x 2/3). A division faster than the LFO can go (25 Hz) plays the next slower one of its group.
// The phase runs free (FREE) or is set back to the cycle's start, the LFO's lowest, at each note begun (NOTES).
enum { RM_DIVS = 7, RM_GROUPS = 3, RM_PHASES = 2, RM_GROUP_NORMAL = 0, RM_GROUP_DOTTED = 1, RM_GROUP_TRIPLET = 2,
       RM_PHASE_FREE = 0, RM_PHASE_NOTES = 1, RM_DIV_START = 2 };
// What the card hands the sound about the clock, once a block.
//   lock      1: locked; div 0..6 (1 bar .. 1/64), group, phase as above
//   period    the effect block's: a 96th of a beat in samples x 2^18; 0: no tempo (the LFO then runs free)
//   notes     a count of the notes begun on this place's instrument (NOTES: a change sets the phase back)
struct RmClock { int lock, div, group, phase; rm_u32 period, notes; };

// floor((n x 2^sh) / d) for 0 < d < 2^31, the quotient under 2^32, by shifts and subtractions: the Blackfin has no
// divide, and no pack offers libgcc's (the Gristleizer's gz_udiv). A few a block, only while locked.
static inline rm_u32 rm_udiv_c(rm_u32 n, rm_u32 d, int sh) {
    // v0.12: the same steps as v0.11's single loop, in two (n's 32 bits, then sh zeros), no branch on the bit's source
    rm_u32 q = 0, r = 0;
    for (int i = 31; i >= 0; --i) {
        r = (r << 1) | ((n >> i) & 1u);
        q <<= 1;
        if (r >= d) { r -= d; q |= 1u; }
    }
    for (int i = 0; i < sh; ++i) {
        r <<= 1;
        q <<= 1;
        if (r >= d) { r -= d; q |= 1u; }
    }
    return q;
}
static inline rm_u32 rm_udiv(rm_u32 n, rm_u32 d, int sh) {
#if defined(__bfin__) && defined(RM_ASM)
    return rm_udiv_bfin(n, d, sh);                       // v0.12: the same steps in assembly (ringmod_chan_bfin.h)
#else
    return rm_udiv_c(n, d, sh);
#endif
}

// A division's cycle (samples, Q8) at `period`: a beat is (period x 3) >> 13 samples, a bar four of them.
static inline rm_u32 rm_lock_len(rm_u32 period, int div, int group) {
    if (period > 1400000000u) period = 1400000000u;               // about 5 beats a minute: (period x 3) under 2^32
    rm_u32 n = (((period * 3u) >> 5) << 2) >> div;
    if (group == RM_GROUP_DOTTED) n += n >> 1;
    else if (group == RM_GROUP_TRIPLET) n -= rm_udiv(n, 3, 0);
    return n;
}
// The LFO's shortest cycle (LFO RATE 1000, 25 Hz), samples Q8: 2^40 / its phase step.
static inline rm_u32 rm_lock_shortest(void) {
    return rm_udiv(1u << 31, rm_raise((rm_u32)RM_INC_LFO, 1000 * RM_OCT_RATE), 9);
}
// The division that plays: `div`, or the next slower of its group while the LFO cannot reach it.
static inline int rm_lock_div(rm_u32 period, int div, int group) {
    rm_u32 least = rm_lock_shortest();
    div = rm_clamp(div, 0, RM_DIVS - 1);
    while (div > 0 && rm_lock_len(period, div, group) < least) --div;
    return div;
}

// The block's clock: works the cycle out again when the tempo or the division changed (keeping the phase's share of
// the cycle), takes the phase from the free LFO when the lock begins, sets it back as PHASE RST says, moves it on by
// the block and sets the LFO's phase from it. Answers 1 when the LFO is locked for this block.
static inline int rm_lock_block(RmState* s, const RmClock* c, rm_u32 frames) {
    if (!c || !c->lock || c->period == 0) { s->lk_on = 0; s->lk_div = -1; return 0; }
    int group = rm_clamp(c->group, 0, RM_GROUPS - 1);
    rm_u32 key = (rm_u32)rm_clamp(c->div, 0, RM_DIVS - 1) | ((rm_u32)group << 4);
    if (!s->lk_on || key != s->lk_key || c->period != s->lk_period) {
        int div = rm_lock_div(c->period, c->div, group);
        rm_u32 n = rm_lock_len(c->period, div, group), share;
        if (s->lk_on && s->lk_n) share = rm_udiv(s->lk_ph < s->lk_n ? s->lk_ph : 0u, s->lk_n, 16);   // Q16
        else { share = s->l_phase >> 16; s->lk_notes = c->notes; }  // from where the free LFO is
        s->lk_ph = (n >> 16) * share + (((n & 0xffffu) * share) >> 16);
        if (s->lk_ph >= n) s->lk_ph = 0;
        s->lk_n = n; s->lk_period = c->period; s->lk_key = key; s->lk_div = div;
        s->lk_on = 1;
    }
    if (c->phase == RM_PHASE_NOTES && c->notes != s->lk_notes) s->lk_ph = 0;   // the cycle's start: the LFO's lowest
    s->lk_notes = c->notes;
    s->lk_ph += frames << 8;
    while (s->lk_ph >= s->lk_n) s->lk_ph -= s->lk_n;               // once at most: a cycle is over 1,700 samples
    s->l_phase = rm_udiv(s->lk_ph, s->lk_n, 32);
    return 1;
}

// The fixed output soft clipper, Q15 in (any size the sum reaches, about +/-3 full scale) to Q15 out: linear up to
// 0.9 full scale, then 0.9 + 0.1 x tanh((x - 0.9) / 0.1), whose slope at the knee is 1. The tanh table ends at
// tanh(4) = 0.99933: the output never passes 32766, so nothing is ever cut.
static inline int rm_soft_clip(int y) {
    int ay = y < 0 ? -y : y;
    if (ay > 29491) {
        int over = ay - 29491;
        ay = 29491 + ((3277 * rm_tanh(over + (over >> 2))) >> 15);
        y = y < 0 ? -ay : ay;
    }
    return y;
}

// The channel pass: one side's audio (Q1.31, in place) against its carrier tu (RM_AUDIO_LEAK - tanh(carrier), Q15).
// v0.12: the C reference; on the unit rm_channel runs rm_chan_bfin (ringmod_chan_bfin.h), the same to the bit.
// f0, f_step: the MIX share and its ramp; g0, g_step: the DRIVE gain and its ramp; c0, c_step: the gain taken back
// (v0.7) and its ramp; *peak: the LEVEL detector.
static inline void rm_channel_c(RmChan* ch, int* audio, const int* tu, rm_u32 frames,
                              int f0, int f_step, int g0, int g_step, int c0, int c_step, int* peak) {
    int in_x1 = ch->in_x1, in_y1 = ch->in_y1, wet_x1 = ch->wet_x1, wet_y1 = ch->wet_y1;
    int dc_x1 = ch->dc_x1, dc_y1 = ch->dc_y1;
    int f = f0, g = g0, c = c0, pk = *peak;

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
        if (av > pk) pk = av;

        // the OTAs
        int vw = rm_mulq15(wet_y1 + vd - wet_x1, RM_A_WET);
        wet_x1 = vd; wet_y1 = vw;
        int tw = rm_tanh((vw * RM_WET_ARG) >> 16) - RM_BLEED;
        int td = rm_tanh((vd * RM_DRY_ARG) >> 16);

        // the ring, the MIX, and the output stage (dry small-signal gain 1, up to ~3 x full scale)
        int ring = (tw * tu[k]) >> 15;
        int sum = ((ring * f) >> 15) + ((td * (32768 - f)) >> 15);
        int y = (sum * RM_OUT_GAIN) >> 14;
        y = (y * c) >> 14;                                // v0.7: DRIVE's gain taken back (|y| < 2^17, c <= 2^14)

        // DC blocker, then the fixed soft clipper
        int yd = rm_mulq15(dc_y1 + y - dc_x1, RM_A_DC);
        dc_x1 = y; dc_y1 = yd;
        audio[k] = (int)((rm_u32)rm_soft_clip(yd) << 16);

        f += f_step; g += g_step; c += c_step;
    }

    ch->in_x1 = in_x1; ch->in_y1 = in_y1; ch->wet_x1 = wet_x1; ch->wet_y1 = wet_y1;
    ch->dc_x1 = dc_x1; ch->dc_y1 = dc_y1;
    *peak = pk;
}

// v0.12: the channel pass by hand in Blackfin assembly (gen_rm.py -> ringmod_chan_bfin.h), on the unit only. Its
// argument block; the offsets are the assembly's.
struct RmChanArgs {
    RmChan* ch; int* audio; const int* tu; rm_u32 frames;
    int f0, f_step, g0, g_step, c0, c_step;
    int* peak; const int* tanh2; rm_u32 ext;
    int* dup;                  // 0, or the right side to get the same samples (the mono shortcut)
    rm_u32 hot;                // 1: the loop with the rails inline (no branch); 0: the rails out of line, counted
    rm_u32 rails;              // out: samples past the rails
    const int* ks;             // RM_KSTREAM: the constants the loops read in turn
};
#if defined(__bfin__) && defined(RM_ASM)
static_assert(__builtin_offsetof(RmChan, in_x1) == 0 && __builtin_offsetof(RmChan, in_y1) == 4
              && __builtin_offsetof(RmChan, wet_x1) == 8 && __builtin_offsetof(RmChan, wet_y1) == 12
              && __builtin_offsetof(RmChan, dc_x1) == 16 && __builtin_offsetof(RmChan, dc_y1) == 20, "RmChan: gen_rm.py's offsets");
static_assert(__builtin_offsetof(RmChanArgs, frames) == 12 && __builtin_offsetof(RmChanArgs, f0) == 16
              && __builtin_offsetof(RmChanArgs, c_step) == 36 && __builtin_offsetof(RmChanArgs, peak) == 40
              && __builtin_offsetof(RmChanArgs, tanh2) == 44 && __builtin_offsetof(RmChanArgs, ext) == 48
              && __builtin_offsetof(RmChanArgs, dup) == 52 && __builtin_offsetof(RmChanArgs, hot) == 56
              && __builtin_offsetof(RmChanArgs, rails) == 60 && __builtin_offsetof(RmChanArgs, ks) == 64, "RmChanArgs: gen_rm.py's offsets");
#endif

// One side's channel pass. ext: tu comes from the live input (up to 32,779: the assembly's EXT loop). dup: 0, or the
// right side, which gets the same samples (the mono shortcut). The assembly packs f and 32768 - f in the halves of one
// word, so it runs when every f of the MIX ramp is 1..32767 (all but a ramp ending at MIX 0..5, whose floor step can
// take f below 1 for a block: then the C). s->hot picks its loop; s->rails, s->rail_n count for the next block's pick.
static inline void rm_channel(RmState* s, RmChan* ch, int* audio, const int* tu, rm_u32 frames, int ext, int* dup,
                              int f0, int f_step, int g0, int g_step, int c0, int c_step, int* peak) {
#if defined(__bfin__) && defined(RM_ASM)
    if (frames) {
        int f_end = f0 + (int)(frames - 1u) * f_step;
        if (f0 >= 1 && f0 <= 32767 && f_end >= 1 && f_end <= 32767) {
            RmChanArgs a;
            a.ch = ch; a.audio = audio; a.tu = tu; a.frames = frames;
            a.f0 = f0; a.f_step = f_step; a.g0 = g0; a.g_step = g_step; a.c0 = c0; a.c_step = c_step;
            a.peak = peak; a.tanh2 = RM_TANH2; a.ext = (rm_u32)ext;
            a.dup = dup; a.hot = s->hot; a.rails = 0; a.ks = RM_KSTREAM;
            rm_chan_bfin(&a);
            s->rails += a.rails; s->rail_n += frames;
            return;
        }
    }
#endif
    (void)s; (void)ext;
    rm_channel_c(ch, audio, tu, frames, f0, f_step, g0, g_step, c0, c_step, peak);
    if (dup) for (rm_u32 k = 0; k < frames; ++k) dup[k] = audio[k];
}

// v0.12: the assembly's loop for this block, from the last: the hot loop (the rails inline: ~23 cycles more a sample)
// while at least 7/16 of the last block's samples went past the rails (out of line each costs ~46 more). Only the cost
// changes, never the sound.
static inline void rm_pick_loop(RmState* s) {
    s->hot = (s->rail_n && s->rails * 16u >= s->rail_n * 7u) ? 1u : 0u;
    s->rails = 0; s->rail_n = 0;
}

static inline int rm_same(const int* a, const int* b, rm_u32 n) {
    if (a == b) return 1;
    int d = 0;
    for (rm_u32 k = 0; k < n; ++k) d |= a[k] ^ b[k];  // no early exit: the same time whatever the audio
    return d == 0;
}

// v0.12: the carrier pass. rm_carrier_c is the reference; on the unit rm_car_bfin (ringmod_chan_bfin.h) does the same
// to the bit. mode 0: the internal carrier, one side; 1: both sides, the right OFFSET (off ramping by off_step); 2: the
// live input's stereo words (phase, c_inc, off then left as they are).
struct RmCarArgs {
    int* tu0; int* tu1; rm_u32 frames;
    rm_u32 phase, c_inc; int inc_step; rm_u32 off; int off_step;
    const int* car2; const int* tanh2; const int* ext; rm_u32 mode;
};
#if defined(__bfin__) && defined(RM_ASM)
static_assert(__builtin_offsetof(RmCarArgs, phase) == 12 && __builtin_offsetof(RmCarArgs, off) == 24
              && __builtin_offsetof(RmCarArgs, car2) == 32 && __builtin_offsetof(RmCarArgs, ext) == 40
              && __builtin_offsetof(RmCarArgs, mode) == 44, "RmCarArgs: gen_rm.py's offsets");
#endif
static inline void rm_carrier_c(RmCarArgs* a) {
    int* tc0 = a->tu0;
    int* tc1 = a->tu1;
    const int* ext = a->ext;
    rm_u32 phase = a->phase, c_inc = a->c_inc, off = a->off;
    if (a->mode == 2) {
        for (rm_u32 k = 0; k < a->frames; ++k) {
            tc0[k] = RM_AUDIO_LEAK - rm_tanh(((ext[2 * k] >> 16) * RM_EXT_ARG) >> 16);
            tc1[k] = RM_AUDIO_LEAK - rm_tanh(((ext[2 * k + 1] >> 16) * RM_EXT_ARG) >> 16);
        }
        return;
    }
    if (a->mode == 0) {
        for (rm_u32 k = 0; k < a->frames; ++k) {
            tc0[k] = RM_AUDIO_LEAK - rm_carrier(phase);
            phase += c_inc;
            c_inc += (rm_u32)a->inc_step;
        }
    } else {
        for (rm_u32 k = 0; k < a->frames; ++k) {
            tc0[k] = RM_AUDIO_LEAK - rm_carrier(phase);
            tc1[k] = RM_AUDIO_LEAK - rm_carrier(phase + off);
            phase += c_inc;
            c_inc += (rm_u32)a->inc_step;
            off += (rm_u32)a->off_step;
        }
    }
    a->phase = phase; a->c_inc = c_inc; a->off = off;
}
static inline void rm_carrier_pass(RmCarArgs* a) {
#if defined(__bfin__) && defined(RM_ASM)
    if (a->frames) { a->car2 = RM_CARRIER2; a->tanh2 = RM_TANH2; rm_car_bfin(a); return; }
#endif
    rm_carrier_c(a);
}

// One block of up to 64 frames of Q1.31 stereo audio, in place. `ext`: the external carrier, interleaved stereo Q1.31
// (2 x frames words: left, right, left, ...), or 0 for the internal oscillator.
// v0.11: `clk` the clock (0: none, the LFO free).
static inline void rm_block_clock(RmState* s, int* left, int* right, rm_u32 frames, const RmValues* v, const int* ext,
                                  const RmClock* clk) {
    if (s->magic != (rm_u32)RM_MAGIC) rm_start(s, v);
    if (frames > (rm_u32)RM_FRAMES) frames = RM_FRAMES;

    // ---- once a block: drift, LFO, carrier frequency, targets of the ramps
    s->drift_c += ((rm_noise(&s->rng) * 8800 >> 15) - s->drift_c) >> 10;
    s->drift_l += ((rm_noise(&s->rng) * 22000 >> 15) - s->drift_l) >> 10;

    if (!rm_lock_block(s, clk, frames)) {                  // v0.11: locked, the clock sets the phase
        rm_u32 l_inc = rm_raise((rm_u32)RM_INC_LFO, rm_clamp(v->rate, 0, 1000) * RM_OCT_RATE + s->drift_l);
        s->l_phase += l_inc << 6;
    }
    int lt = rm_triangle(s->l_phase), lfo;
    if (v->wave) lfo = (s->l_phase & 0x80000000u) ? 32767 : -32767;
    else lfo = rm_clamp((rm_tanh((lt * 11469) >> 16) * RM_SINE_NORM) >> 15, -32767, 32767);
    s->lfo = lfo;

    int oct = ((rm_clamp(v->freq, 0, RM_FREQ_TOP) * RM_OCT_FREQ) >> RM_FREQ_FINE)
            + (((lfo >> 1) * (rm_clamp(v->amount, 0, 100) * RM_OCT_AMOUNT)) >> 14)
            + s->drift_c;
    rm_u32 inc = rm_raise(v->range ? (rm_u32)RM_INC_HI : (rm_u32)RM_INC_LO, oct);
    rm_u32 a = inc >> 16;
    inc -= ((a * a) >> 16) * (rm_u32)RM_SCHMITT;           // the Schmitt trigger's delay
    if (s->c_inc == 0) s->c_inc = inc;
    int inc_step = ((int)(inc - s->c_inc)) >> 6;
    rm_u32 c_inc = s->c_inc, phase = s->c_phase;

    rm_u32 off_to = rm_offset_of(v), off = s->offset;
    int off_step = ((int)(off_to - off)) >> 6;             // within +/-2^31: one block's ramp, no wrap

    int f_to = RM_MIX[rm_clamp(v->mix, 0, 100)], f_step = (f_to - s->mix_f) >> 6;
    int g_to = RM_DRIVE[rm_clamp(v->drive, 0, 100)], g_step = (g_to - s->drive_g) >> 6;
    int c_to = RM_COMP[rm_clamp(v->drive, 0, 100)], c_step = (c_to - s->comp_c) >> 6;
    int peak = 0;                                          // this block's own peak (v0.9: kept apart for the page)

    // ---- carrier pass (shared)
    int* tc0 = s->tu[0];
    int* tc1 = s->tu[1];
    int one_carrier;
    RmCarArgs ca;                                          // v0.12: the pass by itself (rm_carrier_pass)
    ca.tu0 = tc0; ca.tu1 = tc1; ca.frames = frames; ca.phase = phase; ca.c_inc = c_inc; ca.inc_step = inc_step;
    ca.off = off; ca.off_step = off_step; ca.car2 = 0; ca.tanh2 = 0; ca.ext = ext;
    if (ext) {
        ca.mode = 2;
        rm_carrier_pass(&ca);
        one_carrier = 0;
        // the oscillator keeps turning unheard, so that it comes back in step
        phase += c_inc * frames + (rm_u32)inc_step * ((frames * (frames - 1)) >> 1);
        off = off_to;
    } else if (off == 0 && off_to == 0) {
        ca.mode = 0;
        rm_carrier_pass(&ca);
        phase = ca.phase; c_inc = ca.c_inc;
        one_carrier = 1;
    } else {
        ca.mode = 1;
        rm_carrier_pass(&ca);
        phase = ca.phase; c_inc = ca.c_inc;
        one_carrier = 0;
        off = off_to;
    }

    // ---- channel passes
    int mono_audio = rm_same(left, right, frames);
    if (one_carrier && mono_audio) {
        if (s->same < (rm_u32)RM_SNAP_BLOCKS) {
            ++s->same;                                    // still settling: both sides, so the right has no jump
            rm_channel(s, &s->ch[0], left, tc0, frames, ext != 0, 0, s->mix_f, f_step, s->drive_g, g_step, s->comp_c, c_step, &peak);
            rm_channel(s, &s->ch[1], right, tc0, frames, ext != 0, 0, s->mix_f, f_step, s->drive_g, g_step, s->comp_c, c_step, &peak);
            if (s->same == (rm_u32)RM_SNAP_BLOCKS) rm_copy_chan(&s->ch[1], &s->ch[0]);
        } else {
            rm_channel(s, &s->ch[0], left, tc0, frames, ext != 0, right != left ? right : 0, s->mix_f, f_step, s->drive_g,
                       g_step, s->comp_c, c_step, &peak);          // v0.12: the right side written by the same pass
            rm_copy_chan(&s->ch[1], &s->ch[0]);
        }
    } else {
        s->same = 0;
        rm_channel(s, &s->ch[0], left, tc0, frames, ext != 0, 0, s->mix_f, f_step, s->drive_g, g_step, s->comp_c, c_step, &peak);
        rm_channel(s, &s->ch[1], right, one_carrier ? tc0 : tc1, frames, ext != 0, 0, s->mix_f, f_step, s->drive_g, g_step,
                   s->comp_c, c_step, &peak);
    }

    s->c_phase = phase;
    s->c_inc = inc;
    s->offset = off;
    s->mix_f = f_to; s->drive_g = g_to; s->comp_c = c_to;
    s->hit = peak;
    rm_pick_loop(s);
    int held = rm_mulq15(s->peak, 32667);                  // 64 frames of the 0.47 s release
    s->peak = peak > held ? peak : held;
}

static inline void rm_block(RmState* s, int* left, int* right, rm_u32 frames, const RmValues* v, const int* ext) {
    rm_block_clock(s, left, right, frames, v, ext, 0);
}

// What the page shows, from the display thread: the carrier and LFO frequency in tenths of a hertz.
static inline rm_u32 rm_tenths(rm_u32 inc) {      // inc x 44100 x 10 / 2^32
    return (((inc >> 16) * 27563u) >> 12) + (((inc & 0xffffu) * 27563u + (1u << 27)) >> 28);   // 441000 / 2^32 = 27563 / 2^28
}

static inline rm_u32 rm_carrier_tenths(const RmValues* v) {
    int oct = (rm_clamp(v->freq, 0, RM_FREQ_TOP) * RM_OCT_FREQ) >> RM_FREQ_FINE;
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
