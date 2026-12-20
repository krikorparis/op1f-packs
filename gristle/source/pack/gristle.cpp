// gristle: the Gristleizer (Pedal Parts' PCB of 2016 after R. Gwinn's "Guitar Effects Pedal", Practical Electronics,
// July 1975) as an effect of the unit's own lists, through levels 8 and 10 of the base and base 65's more values
// (module/build_r6e_card.h). It changes no place of the firmware. The sound is gristle_dsp.h; this file is the card's
// functions and the page (pictures: gristle_page.h).
//
// What the owner meets (v0.1.4: v0.1.1 = v0.1 with v0.2's finer SPEED steps and a take-back that cuts less at high
// DRIVE; v0.1.2 the FET's gate below -3.5 V and C3 past 4 V in the sound, no recompute while IC2B is held, SHAPE from
// 53, the SHAPE wave on the shift page; v0.1.3 the pack turns all four values and DRIVE in fine steps with speed, shift
// + grey click sets the balanced triangle, the bolt as v0.1 drew it with BIAS for its brightness; v0.1.4 (Krikor
// 2026-12-15) SHAPE fixed where rise = fall, the LFO locked to the tempo on a blue click, shift + grey click BIAS clean,
// BIAS in volts, the band and the bolt as outlines at low DEPTH and BIAS; v0.1.4 beta (Krikor, for the beta testers):
// shift + grey turns PHASE RST, a red click the group, DRIVE shown as HEADROOM, SPEED with Hz; v0.1.6 (Krikor 2026-12-20)
// SPEED's WIDE range to 99 Hz on shift + blue click, DRIVE -12 .. +12 dB in HEADROOM's place, the level cap, the INPUT
// modes on shift + red click; v0.1.7 (Krikor 2026-12-20) SPEED shown as RATE, the rate on both pages with the wave's
// logo, WIDE label-sized, PHASE RST only FREE / NOTES, MIX a horizontal bar, the bottom row lowered):
//   `gristleizer` in the unit's lists of effects (a sound's shift and T3; the master's on the mixer). It stands on the
//   unit's `nitro`: a sound saved with it keeps nitro's name and knobs, switched off, and plays dry without the pack.
//   Stereo: one LFO, two audio paths, each with its own FET (the right one pinches off 0.09 V lower).
//   The four knobs, which the unit's LFOs may move too (the pedal's own: SPEED, DEPTH, BIAS; LEVEL became MIX):
//     speed  blue    the LFO, 0..8000 (v0.1.1: eighths of v0.1's steps): the 10kA pot, 0.0 (it creeps) to 39 Hz.
//                    On the page the pack turns it itself, as the MF-102's FREQ: a slow turn 5 steps a detent, a
//                    fast one up to 200, by the detents of the last 100 ms (SPIN_STEP)           page: top left, Hz
//                    v0.1.3: DEPTH, BIAS, MIX and DRIVE too, all 0..1000 shown 0..100: slow 5 a detent (200 detents,
//                    two a shown unit), faster up to 60
//     depth  ochre   0..1000 (v0.1.3; shown 0..100): the 10kB pot, how much of the LFO reaches the FET       page: bottom left
//     bias   grey    0..1000: the 100kB pot from 35 % to fully clockwise (below 35 % the FET stays fully open even
//                    with DEPTH full: that part of the pot does nothing); clockwise pinches the FET: louder VCA,
//                    lower VCF. v0.1.4: shown as its wiper's volts (+2.94 V .. -8.30 V); the bolt black with a white
//                    outline at 0 .. white with its black edge at 1000                   page: top right, volts
//     mix    red     0 dry .. 1000 the pedal alone (v0.1.3; shown 0..100)                                  page: bottom right (bar)
//   On its page, shift and a knob (kept with the sound as more values; an LFO layer may move them too):
//     shift + blue   wave   S1: rising ramp, falling ramp, triangle, square
//     shift + ochre  mode   SW2: VCA / VCF
//     shift + grey   phase  PHASE RST (v0.1.4 beta), heard while locked: FREE <-> NOTES (each note begun); v0.1.7:
//                           START and BARS gone (stored 0 / 3 as before; 1, 2 of an older sound read FREE). SHAPE is
//                           fixed (gristle_dsp.h)
//     shift + red    drive  0..1000 (v0.1.3): the level into the pedal around a guitar's (1.0 full scale = 0.25 V at
//                           500); the gain is taken back at the output (see gristle_dsp.h). v0.1.6 (Krikor 2026-12-20):
//                           shown and turned as DRIVE again, -12.0 .. +12.0 dB (v0.1.4 beta .. v0.1.5: HEADROOM, +24 ..
//                           -24 dB): a sound saved with v0.1.5 comes back with the same number, 12 dB nearer the middle
//                           at the ends
//   The clicks (v0.1.4, Krikor 2026-12-15; kept with the sound as more values):
//     blue           the LFO locked to the unit's tempo, or free again. Locked, SPEED's turns step the divisions
//                    (1 bar .. 1/64, one a detent), shown in SPEED's place under SYNC
//     red            while locked (v0.1.4 beta: no shift): the group, normal -> dotted -> triplet
//     shift + grey   BIAS clean: the gate's swing centred in the FET's range (gz_bias_clean)
//     shift + blue   v0.1.6: SPEED's range NORMAL (0.01 .. 39 Hz, as before) / WIDE (0.04 .. 99 Hz: our law, IC3A's
//                    current x 2.56; the V3 Tabletop's top); WIDE shows a small white tag beside SPEED (and WAVE)
//     shift + red    v0.1.6: INPUT mode: NORMAL -> INPUT (the unit's live input, mic or line in, through the pedal in
//                    the place's own sound's place, which is then not heard) -> INPUT + SIGNAL (their sum, saturating)
//                    -> NORMAL. A small white tag and the input's icon beside MIX (and DRIVE); with no mic or line
//                    input open, the place's sound goes through as in NORMAL and the icon is a red crossed socket.
//   The other clicks stay the unit's. The SHAPE and OST trimmers are fixed (the triangle as even as Q2 makes it).
//   A fixed soft clipper at the output keeps every sample below full scale.
//
// The live input (v0.1.6, as The Ring's EXT: MF102_RingMod/pack/ringmod/ringmod.cpp, README "The live input"): read
// from where OS 1.7.3 keeps its input block; the base offers no way to it, so the pack is for OS 1.7.3 only (its
// catalog entry says so). Read only; no place of the firmware is changed.
//   0x119025a0  the input block: 64 frames, left and right interleaved, Q1.31, the source the input screen selects
//   0x11902e48  the input's kind: 0 mic (the headset's when byte 0x8490cc92 is not 0), 1 line in, 2 radio, 3 USB,
//               4 resampling: only 0 and 1 are taken (as The Ring)
// The unit's own monitoring of the input (heard dry beside the effect) is the firmware's: the pack cannot mute it.
//
// The threads: `process` runs on the audio thread and touches only its block, its working memory, the input block
// (read) and a few words per place for the page. The input function only counts shift turns. The frame function reads them, sets the more
// values, logs and paints. Nothing logs from the audio thread.

#include "build_r6e_card.h"
// v0.1.5: on the unit the frames of each block run in hand-written Blackfin assembly (gristle_bfin.h, written by
// opt/asm/gen_bfin.py), bit for bit gz_frames_c of gristle_dsp.h; the C stays the reference for the computer's tests.
#if defined(__bfin__)
#define GZ_ASM 1
#endif
#include "gristle_dsp.h"
#include "gristle_bfin.h"
#include "gristle_page.h"

typedef unsigned int u32;

enum { ASK = 0, BLOCK_LEVEL_8 = 44, FRAME_LEVEL_4 = 40, INPUT_LEVEL_2 = 36, KNOBS = 4, PLACES = 96, STEP = 1024 };
enum { KNOB_SPEED = 0, KNOB_DEPTH = 1, KNOB_BIAS = 2, KNOB_MIX = 3 };
// The more values, in the order the recipe declares them: never moved, new ones at the end. MORE_SHAPE is kept but no
// longer read (v0.1.4: SHAPE fixed).
enum { MORE_WAVE = 0, MORE_MODE = 1, MORE_SHAPE = 2, MORE_DRIVE = 3, MORE_LOCK = 4, MORE_DIV = 5, MORE_GROUP = 6,
       MORE_PHASE = 7, MORE_WIDE = 8, MORE_INPUT = 9, MORE_COUNT = 10 };   // v0.1.6: WIDE, INPUT
enum { INPUT_NORMAL = 0, INPUT_ALONE = 1, INPUT_SIGNAL = 2, INPUT_MODES = 3 };   // v0.1.6: MORE_INPUT's values
enum { HEARD_SIGNAL = 0, HEARD_INPUT = 1, HEARD_NO_INPUT = 2 };                // what a place's block took
static_assert(sizeof(GzState) <= 256, "the state fits the working memory the recipe asks for");

extern "C" const Op1fCard op1f_card_gristle OP1F_NAMED("op1f_card_gristle");

static const int MORE_START[MORE_COUNT] = { GZ_WAVE_TRI, GZ_MODE_VCA, GZ_SHAPE_START, GZ_DRIVE_START, 0, GZ_DIV_START,
                                            GZ_GROUP_NORMAL, GZ_PHASE_FREE, 0, INPUT_NORMAL };
static const int MORE_HIGH[MORE_COUNT] = { 3, 1, 100, 1000, 1, GZ_DIVS - 1, GZ_GROUPS - 1, GZ_PHASES - 1, 1, INPUT_MODES - 1 };

// The values the pack turns itself on its page, a step a detent by how fast the knob turns (v0.1.1: SPEED, as the
// MF-102 pack's FREQ; v0.1.3, Krikor 2026-12-15: DEPTH, BIAS, MIX and DRIVE too, all four 0..1000 and shown 0..100, so
// that a slow turn takes two detents a shown unit and the sound moves in fine steps: "an analog emulation, there are no
// steps on the machine"). SPIN_STEP[k][n]: the steps of a detent when n detents of that knob came in the last
// SPIN_WINDOW ms, this one included (the last for more). Slow: SPEED 1600 detents, the others 200.
enum { SPIN_WINDOW = 100, SPIN_SPEEDS = 12, SPIN_HISTORY = 8, SPINS = 5, SPIN_DRIVE = 4 };
static const int SPIN_STEP[SPINS][SPIN_SPEEDS] = {
    { 5, 5, 10, 20, 20, 40, 40, 80, 80, 120, 160, 200 },  // SPEED 0..8000
    { 5, 5, 5, 10, 10, 15, 20, 25, 30, 40, 50, 60 },      // DEPTH 0..1000
    { 5, 5, 5, 10, 10, 15, 20, 25, 30, 40, 50, 60 },      // BIAS 0..1000
    { 5, 5, 5, 10, 10, 15, 20, 25, 30, 40, 50, 60 },      // MIX 0..1000
    { 5, 5, 5, 10, 10, 15, 20, 25, 30, 40, 50, 60 },      // DRIVE 0..1000 (a more value: shift + red)
};
static const int SPIN_TOP[SPINS] = { GZ_SPEED_TOP, 1000, 1000, 1000, 1000 };

// ---------------------------------------------------------------- v0.1.6: the unit's live input (OS 1.7.3)

#ifndef GZ_INPUT_BLOCK                                        // a computer test points these at words of its own
#define GZ_INPUT_BLOCK ((const int*)0x119025a0u)
#define GZ_INPUT_KIND (*(const volatile u32*)0x11902e48u)
#define GZ_HEADSET (*(const volatile unsigned char*)0x8490cc92u)
#endif

static inline const int* live_input() {
    if (GZ_INPUT_KIND > 1u) return 0;                     // the mic (and the headset's) and line in only
    return GZ_INPUT_BLOCK;
}

// ---------------------------------------------------------------- the sound, on the audio thread

// What each place's page shows of the sound: written by `process`, read by the frame function, single words.
static volatile int lamp_led[PLACES];       // Q3's rate LED at the block's end
static volatile int lamp_peak[PLACES];      // the wet peak since the frame last read it (Q15 of full scale)
static volatile int lamp_clip[PLACES];      // samples past an op amp's knee since the frame last read it
static volatile int lamp_div[PLACES];       // v0.1.4: the division that plays while locked, else -1 (0: none yet)
static volatile int lamp_speed[PLACES];     // v0.1.4: the SPEED of the rate that plays (the knob's, or the lock's)
static volatile int lamp_seen[PLACES];      // v0.1.4: 1 once a block ran at that place
static volatile int lamp_heard[PLACES];     // v0.1.6: HEARD_SIGNAL, HEARD_INPUT or HEARD_NO_INPUT

// v0.1.4: the notes begun on each instrument (the notes heard: any thread), for PHASE RST's NOTE.
static volatile u32 notes_begun[2];

extern "C" void gristle_note(const Op1fNote* event) OP1F_NAMED("gristle_note");
extern "C" void gristle_note(const Op1fNote* event) {
    if (event->bytes < 24u || event->what != (u32)OP1F_NOTE_BEGINS || event->host > 1u) return;
    notes_begun[event->host] = notes_begun[event->host] + 1u;
}

// The instrument a place belongs to: the synth's slots 0..7, the drum's 8..15; the master and a pack's run hear both.
static u32 notes_of(u32 place) {
    if (place < (u32)OP1F_PLACE_DRUM) return notes_begun[0];
    if (place < (u32)OP1F_PLACE_MASTER) return notes_begun[1];
    return notes_begun[0] + notes_begun[1];
}

static int more_or_start(const int* more, unsigned count, int i) { return more && count > (u32)i ? more[i] : MORE_START[i]; }

extern "C" void gristle_process(const Op1fEffectBlock* now) OP1F_NAMED("gristle_process");
extern "C" void gristle_process(const Op1fEffectBlock* now) {
    if (now->bytes < (u32)BLOCK_LEVEL_8 || now->state == 0) return;   // no memory: the sound goes by dry
    GzState* s = (GzState*)now->state;
    unsigned count = 0;
    const int* more = op1f_more_of_effect(now, &count);
    GzValues v;
    v.speed = now->values[KNOB_SPEED];
    v.depth = now->values[KNOB_DEPTH];
    v.bias = now->values[KNOB_BIAS];
    v.mix = now->values[KNOB_MIX];
    v.wave = more_or_start(more, count, MORE_WAVE);
    v.mode = more_or_start(more, count, MORE_MODE);
    v.shape = GZ_SHAPE_FIXED;                                      // v0.1.4: the more value is no longer read
    v.drive = more_or_start(more, count, MORE_DRIVE);
    v.wide = more_or_start(more, count, MORE_WIDE) != 0;          // v0.1.6
    // v0.1.6: the INPUT modes: the live input in the place's own sound's place, or added to it (saturating)
    int input = more_or_start(more, count, MORE_INPUT), heard = HEARD_SIGNAL;
    if (input == INPUT_ALONE || input == INPUT_SIGNAL) {
        const int* ext = live_input();
        if (ext) { gz_take_input(now->left, now->right, ext, now->frames > (u32)GZ_FRAMES ? (u32)GZ_FRAMES : now->frames, input == INPUT_SIGNAL); heard = HEARD_INPUT; }
        else heard = HEARD_NO_INPUT;                               // no mic or line input open: the signal, as NORMAL
    }
    GzClock c;
    c.lock = more_or_start(more, count, MORE_LOCK);
    c.div = more_or_start(more, count, MORE_DIV);
    c.group = more_or_start(more, count, MORE_GROUP);
    c.phase = more_or_start(more, count, MORE_PHASE);
    c.period = now->period; c.playing = now->playing != 0;
    c.notes = notes_of(now->place);                                // v0.1.7: the tape's place no longer read (BARS gone)
    if (now->fresh) gz_start(s, &v);
    gz_block_clock(s, now->left, now->right, now->frames, &v, &c);
    if (now->place < (u32)PLACES) {
        lamp_led[now->place] = s->led;
        if (s->peak > lamp_peak[now->place]) lamp_peak[now->place] = s->peak;
        lamp_clip[now->place] = lamp_clip[now->place] + s->clip;
        lamp_div[now->place] = s->lk_on ? s->lk_div : -1;
        lamp_speed[now->place] = s->lk_on ? s->lk_speed : v.speed;
        lamp_seen[now->place] = 1;
        lamp_heard[now->place] = heard;
    }
}

// ---------------------------------------------------------------- the knobs on the page

static volatile u32 shown_where, shown_how;

extern "C" void gristle_shown(unsigned where, unsigned how) OP1F_NAMED("gristle_shown");
extern "C" void gristle_shown(unsigned where, unsigned how) {
    shown_where = where;
    shown_how = how;
}

// Shift turns of each knob, written by the input function only, and what of them the frame function has used.
static volatile int turned[KNOBS];
static int used[KNOBS];
static volatile int spin_turned[SPINS];                    // the knobs the pack turns itself (SPIN_STEP), and DRIVE
static int spin_used[SPINS];
// The knobs' clicks (keys 54..57, blue..red). v0.1.4 (Krikor 2026-12-15): blue alone locks the LFO to the tempo (or
// frees it); red alone steps the group while locked (v0.1.4 beta; was shift + red); shift + grey sets BIAS clean.
// Counted here, applied by the frame function. (v0.1.3: shift + grey set SHAPE 86; v0.1.4 before the beta: shift +
// ochre stepped PHASE RST, now shift + grey's turns.)
enum { KEY_BLUE_CLICK = 54, KEY_OCHRE_CLICK = 55, KEY_GREY_CLICK = 56, KEY_RED_CLICK = 57 };
enum { CLICK_LOCK = 0, CLICK_CLEAN = 1, CLICK_GROUP = 2, CLICK_WIDE = 3, CLICK_INPUT = 4, CLICKS = 5 };   // v0.1.6: WIDE, INPUT
static volatile int clicked[CLICKS];
static int click_used[CLICKS];
static volatile int lock_shown;                            // the shown place's lock, as the frame function last read it

extern "C" int gristle_input(const Op1fInput* event) OP1F_NAMED("gristle_input");
extern "C" int gristle_input(const Op1fInput* event) {
    if (event->bytes < (u32)INPUT_LEVEL_2 || !event->mine) return 0;
    if (event->what == (u32)OP1F_TURN && event->key < (u32)KNOBS) {
        if (!event->shift) spin_turned[event->key] += event->turn;               // the four values: ours (v0.1.3)
        else if (event->key == (u32)KNOB_MIX) spin_turned[SPIN_DRIVE] += event->turn;   // DRIVE, with steps by speed
        else turned[event->key] += event->turn;                                  // WAVE, MODE, PHASE RST: a step a detent
        return 1;                                         // every knob turn on this page is ours
    }
    if (event->what != (u32)OP1F_DOWN && event->what != (u32)OP1F_DOWN_SHIFT) return 0;
    int shifted = event->what == (u32)OP1F_DOWN_SHIFT || event->shift;
    int c = -1;
    if (event->key == (u32)KEY_BLUE_CLICK && !shifted) c = CLICK_LOCK;
    else if (event->key == (u32)KEY_GREY_CLICK && shifted) c = CLICK_CLEAN;
    else if (event->key == (u32)KEY_RED_CLICK && !shifted && lock_shown) c = CLICK_GROUP;
    else if (event->key == (u32)KEY_BLUE_CLICK && shifted) c = CLICK_WIDE;          // v0.1.6
    else if (event->key == (u32)KEY_RED_CLICK && shifted) c = CLICK_INPUT;          // v0.1.6
    if (c < 0) return 0;                                  // keys, and the other clicks, are the unit's
    clicked[c] = clicked[c] + 1;
    return 1;
}

static const char LOG_FILE[] = "op1f/gristle.cpp";        // the log shows "gristle"

static int clamp_int(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

static int spin_set[KNOBS][PLACES];

// The shift turns since the last frame, applied to the place whose page is up: a step of a value a detent. Blue WAVE,
// ochre MODE, grey PHASE RST (v0.1.4 beta; SHAPE is fixed). Red's (DRIVE) is a spin, below.
static const int SHIFT_MORE[KNOBS - 1] = { MORE_WAVE, MORE_MODE, MORE_PHASE };
static void apply_controls(u32 where) {
    for (u32 i = 0; i < (u32)KNOBS - 1u; ++i) {
        int delta = turned[i] - used[i];
        int steps = delta / STEP;                         // STEP is a power of two: a shift, not a division
        if (steps == 0) continue;
        used[i] += steps * STEP;
        int value = 0, k = SHIFT_MORE[i];
        if (op1f_more_get(&op1f_card_gristle, ASK, where, (u32)k, &value) != 0) continue;
        if (k == MORE_PHASE) {                            // v0.1.7: FREE (0) <-> NOTES (3); an old 1, 2 is FREE
            op1f_more_set(&op1f_card_gristle, ASK, where, (u32)k, steps > 0 ? (int)GZ_PHASE_NOTE : (int)GZ_PHASE_FREE);
            continue;
        }
        op1f_more_set(&op1f_card_gristle, ASK, where, (u32)k, clamp_int(value + steps, 0, MORE_HIGH[k]));
    }
}

// The pack's own turns (v0.1.1 SPEED, v0.1.3 all four values and DRIVE): each detent moves SPIN_STEP[k][n] steps, n
// the detents of that knob in the last SPIN_WINDOW ms. A value read back within 2 steps of what the pack set is taken as
// what it set (the unit's knob words round: a read-back can be a step low), so slow turns stay even.
static struct { u32 ms[SPIN_HISTORY]; int n[SPIN_HISTORY]; u32 at; } spin[SPINS];

static int spin_speed(u32 k, u32 ms, int detents) {
    int dir = detents > 0 ? 1 : -1, n = detents * dir;
    for (u32 i = 0; i < (u32)SPIN_HISTORY; ++i) {
        int d = spin[k].n[i];
        if (d == 0 || (d > 0) != (dir > 0) || ms - spin[k].ms[i] > (u32)SPIN_WINDOW) continue;
        n += d * dir;
    }
    spin[k].ms[spin[k].at] = ms; spin[k].n[spin[k].at] = detents;
    spin[k].at = (spin[k].at + 1u) & (u32)(SPIN_HISTORY - 1);
    return n;
}

static void apply_spins(u32 where, u32 ms) {
    for (u32 k = 0; k < (u32)SPINS; ++k) {
        int delta = spin_turned[k] - spin_used[k];
        int detents = delta / STEP;                       // STEP is a power of two: a shift, not a division
        if (detents == 0) continue;
        spin_used[k] += detents * STEP;
        int n = spin_speed(k, ms, detents);
        int step = SPIN_STEP[k][n < SPIN_SPEEDS ? n : SPIN_SPEEDS - 1];
        int value = 0;
        if (k == (u32)SPIN_DRIVE) {                       // v0.1.6: turned as DRIVE again, clockwise more (v0.1.4 beta: HEADROOM)
            if (op1f_more_get(&op1f_card_gristle, ASK, where, MORE_DRIVE, &value) != 0) continue;
            op1f_more_set(&op1f_card_gristle, ASK, where, MORE_DRIVE, clamp_int(value + detents * step, 0, SPIN_TOP[k]));
            continue;
        }
        if (k == (u32)KNOB_SPEED) {                       // v0.1.4: locked, a detent is a division (clockwise faster)
            int lock = 0;
            if (op1f_more_get(&op1f_card_gristle, ASK, where, MORE_LOCK, &lock) == 0 && lock) {
                if (op1f_more_get(&op1f_card_gristle, ASK, where, MORE_DIV, &value) != 0) continue;
                op1f_more_set(&op1f_card_gristle, ASK, where, MORE_DIV, clamp_int(value + detents, 0, GZ_DIVS - 1));
                continue;
            }
        }
        if (op1f_param_get(&op1f_card_gristle, ASK, where, k, &value) != 0) continue;
        if (where < (u32)PLACES && value - spin_set[k][where] <= 2 && spin_set[k][where] - value <= 2) value = spin_set[k][where];
        int to = clamp_int(value + detents * step, 0, SPIN_TOP[k]);
        if (where < (u32)PLACES) spin_set[k][where] = to;
        op1f_param_set(&op1f_card_gristle, ASK, where, k, to);
    }
}

// v0.1.4: the clicks since the last frame (each counts once, however many came).
static void apply_clicks(u32 where) {
    int value = 0;
    if (clicked[CLICK_LOCK] != click_used[CLICK_LOCK]) {
        click_used[CLICK_LOCK] = clicked[CLICK_LOCK];
        if (op1f_more_get(&op1f_card_gristle, ASK, where, MORE_LOCK, &value) == 0)
            op1f_more_set(&op1f_card_gristle, ASK, where, MORE_LOCK, value ? 0 : 1);
    }
    if (clicked[CLICK_GROUP] != click_used[CLICK_GROUP]) {
        click_used[CLICK_GROUP] = clicked[CLICK_GROUP];
        int lock = 0;
        if (op1f_more_get(&op1f_card_gristle, ASK, where, MORE_LOCK, &lock) == 0 && lock
            && op1f_more_get(&op1f_card_gristle, ASK, where, MORE_GROUP, &value) == 0)
            op1f_more_set(&op1f_card_gristle, ASK, where, MORE_GROUP, value >= GZ_GROUPS - 1 ? 0 : value + 1);
    }
    if (clicked[CLICK_WIDE] != click_used[CLICK_WIDE]) {     // v0.1.6: SPEED's range NORMAL / WIDE
        click_used[CLICK_WIDE] = clicked[CLICK_WIDE];
        if (op1f_more_get(&op1f_card_gristle, ASK, where, MORE_WIDE, &value) == 0)
            op1f_more_set(&op1f_card_gristle, ASK, where, MORE_WIDE, value ? 0 : 1);
    }
    if (clicked[CLICK_INPUT] != click_used[CLICK_INPUT]) {   // v0.1.6: NORMAL -> INPUT -> INPUT + SIGNAL -> NORMAL
        click_used[CLICK_INPUT] = clicked[CLICK_INPUT];
        if (op1f_more_get(&op1f_card_gristle, ASK, where, MORE_INPUT, &value) == 0)
            op1f_more_set(&op1f_card_gristle, ASK, where, MORE_INPUT, value >= INPUT_MODES - 1 ? 0 : (value < 0 ? 0 : value + 1));
    }
    if (clicked[CLICK_CLEAN] != click_used[CLICK_CLEAN]) {   // BIAS clean, at the rate that plays (the lock's too)
        click_used[CLICK_CLEAN] = clicked[CLICK_CLEAN];
        GzValues v;
        v.speed = 3600; v.depth = 600; v.bias = 700; v.mix = 1000; v.shape = GZ_SHAPE_FIXED; v.drive = GZ_DRIVE_START;
        v.wave = GZ_WAVE_TRI; v.mode = GZ_MODE_VCA; v.wide = 0;
        op1f_more_get(&op1f_card_gristle, ASK, where, MORE_WIDE, &v.wide);   // v0.1.6: the take-back's rate axis of the range
        op1f_param_get(&op1f_card_gristle, ASK, where, KNOB_SPEED, &v.speed);
        op1f_param_get(&op1f_card_gristle, ASK, where, KNOB_DEPTH, &v.depth);
        op1f_more_get(&op1f_card_gristle, ASK, where, MORE_WAVE, &v.wave);
        int speed = where < (u32)PLACES && lamp_seen[where] ? lamp_speed[where] : v.speed;
        int to = gz_bias_clean(&v, speed);
        if (where < (u32)PLACES) spin_set[KNOB_BIAS][where] = to;
        op1f_param_set(&op1f_card_gristle, ASK, where, KNOB_BIAS, to);
    }
}

// ---------------------------------------------------------------- the page (T3)

static const unsigned BLUE = OP1F_COLOUR(0x3c, 0x60, 0x87), OCHRE = OP1F_COLOUR(0x8a, 0x65, 0x3c);
static const unsigned GREY = OP1F_COLOUR(0xa2, 0xa4, 0xa6), RED = OP1F_COLOUR(0xe5, 0x28, 0x17);
static const unsigned WHITE = OP1F_COLOUR(0xcd, 0xd0, 0xc2), BLACK = OP1F_COLOUR(0, 0, 0);
static const unsigned DARK = OP1F_COLOUR(0x30, 0x30, 0x30);
static const unsigned DIM_TEXT = OP1F_COLOUR(0x60, 0x62, 0x64);   // v0.1.4: PHASE RST while the LFO runs free
enum { MEDIUM_DY = 4 };                                    // v0.1.4: the medium size, a little lower than the numerals' top
// the flag's colours, from Krikor's graphic
static const unsigned FLAG_RED = OP1F_COLOUR(0xff, 0x0e, 0x0e), FLAG_DARK = OP1F_COLOUR(0x40, 0x04, 0x04);
static const unsigned BOLT_GREY = OP1F_COLOUR(0xdb, 0xe0, 0xe2), BOLT_DIM = OP1F_COLOUR(0x6e, 0x70, 0x71);
static const unsigned BOLT_WHITE = OP1F_COLOUR(0xff, 0xff, 0xff);

// A whole number as text, with no division.
static void number_text(char* out, u32 n) {
    static const u32 POWER[5] = { 10000, 1000, 100, 10, 1 };
    u32 at = 0, started = 0;
    for (u32 p = 0; p < 5; ++p) {
        u32 d = 0;
        while (n >= POWER[p]) { n -= POWER[p]; ++d; }
        if (d || started || p == 4) { out[at++] = (char)('0' + d); started = 1; }
    }
    out[at] = 0;
}

// Hundredths of a hertz as text: "0.01Hz" below 1 Hz, "3.92Hz" below 10, "12.4Hz" below 100 (v0.1.4 beta: with Hz).
static void hertz_text(char* out, u32 h100) {
    u32 whole = 0;
    while (h100 >= 100) { h100 -= 100; ++whole; }
    number_text(out, whole);
    u32 at = 0; while (out[at]) ++at;
    u32 tenths = 0;
    while (h100 >= 10) { h100 -= 10; ++tenths; }
    out[at++] = '.'; out[at++] = (char)('0' + tenths);
    if (whole < 10) out[at++] = (char)('0' + h100);
    out[at++] = 'H'; out[at++] = 'z'; out[at] = 0;
}

// A value of 0..1000 as shown: 0..100, whole (v / 10 rounded down, without a division; exact for 0..1000). v0.1.3:
// a slow detent is 5, so two detents a shown unit.
static int shown100(int v) { return (clamp_int(v, 0, 1000) * 6554) >> 16; }

// v0.1.4: BIAS as its wiper's volts, two decimals: "-2.68V" (Q24 in).
static void volts_text(char* out, int v) {
    u32 at = 0;
    if (v < 0) { out[at++] = '-'; v = -v; }
    u32 c = (((u32)v >> 8) * 100u + 32768u) >> 16;        // hundredths, rounded (v under 128 V)
    u32 whole = 0;
    while (c >= 100) { c -= 100; ++whole; }
    number_text(out + at, whole);
    while (out[at]) ++at;
    u32 tenths = 0;
    while (c >= 10) { c -= 10; ++tenths; }
    out[at++] = '.'; out[at++] = (char)('0' + tenths); out[at++] = (char)('0' + c); out[at++] = 'V'; out[at] = 0;
}

// v0.1.6: DRIVE (0..1000) as the level into the pedal: -12.0 .. +12.0 dB, 0 at 500 (0.024 dB a step). (v0.1.4: -24 ..
// +24 dB; v0.1.4 beta .. v0.1.5 shown as HEADROOM, its opposite.)
static int drive_tenths_db(int d) { return (int)(((u32)clamp_int(d, 0, 1000) * 15729u + 32768u) >> 16) - 120; }   // d x 0.24
// v0.1.4 beta: no '+' (the slot holds "-12.0dB"; a '+' made it 2 px too wide at 24 dB), as BIAS's volts.
static void db_text(char* out, int tenths) {
    u32 at = 0;
    if (tenths < 0) { out[at++] = '-'; tenths = -tenths; }
    u32 t = (u32)tenths, whole = 0;
    while (t >= 10) { t -= 10; ++whole; }
    number_text(out + at, whole);
    while (out[at]) ++at;
    out[at++] = '.'; out[at++] = (char)('0' + t); out[at++] = 'd'; out[at++] = 'B'; out[at] = 0;
}

// v0.1.4: a locked division: "1/1" (a bar) .. "1/64", then "." dotted or "T" triplet.
static void division_text(char* out, int div, int group) {
    static const char* const DEN[GZ_DIVS] = { "1", "2", "4", "8", "16", "32", "64" };
    const char* d = DEN[clamp_int(div, 0, GZ_DIVS - 1)];
    u32 at = 0;
    out[at++] = '1'; out[at++] = '/';
    while (*d) out[at++] = *d++;
    if (group == GZ_GROUP_DOTTED) out[at++] = '.'; else if (group == GZ_GROUP_TRIPLET) out[at++] = 'T';
    out[at] = 0;
}

static const GpGlyph* glyph_of(char c) {
    for (u32 i = 0; GPP_GLYPH_CHARS[i]; ++i) if (GPP_GLYPH_CHARS[i] == c) return &GPP_GLYPH[i];
    return 0;
}
static const GpGlyph* mglyph_of(char c) {
    for (u32 i = 0; GPP_MGLYPH_CHARS[i]; ++i) if (GPP_MGLYPH_CHARS[i] == c) return &GPP_MGLYPH[i];
    return 0;
}

// While switched off the whole page is dimmed to half, as the unit's own effect pages: colours scaled by page_dim / 256.
enum { DIM_OFF = 128 };
static int page_dim = 256;
static unsigned C(unsigned c) {
    if (page_dim >= 256) return c;
    int r = (int)(c >> 11), g = (int)((c >> 5) & 63u), b = (int)(c & 31u);
    r = (r * page_dim) >> 8; g = (g * page_dim) >> 8; b = (b * page_dim) >> 8;
    return ((unsigned)r << 11) | ((unsigned)g << 5) | (unsigned)b;
}

// Between two RGB565 colours: w 0 (a) .. 256 (b), with shifts only.
static unsigned blend(unsigned a, unsigned b, int w) {
    int ar = (int)(a >> 11), ag = (int)((a >> 5) & 63u), ab = (int)(a & 31u);
    int br = (int)(b >> 11), bg = (int)((b >> 5) & 63u), bb = (int)(b & 31u);
    ar += ((br - ar) * w) >> 8; ag += ((bg - ag) * w) >> 8; ab += ((bb - ab) * w) >> 8;
    return ((unsigned)ar << 11) | ((unsigned)ag << 5) | (unsigned)ab;
}

// The flag (Krikor's graphic, drawn as v0.1/v0.1.1 drew it: no fold, no break-up): the red band is the rate LED (Q3:
// lit while the ramp is above 0.6 V; it glows on for a frame and fades over a few), the bolt's black edge turns red
// while an op amp of the audio path clips (held a few frames). v0.1.4 (Krikor 2026-12-15), low values as outlines:
// the band is outlined in the LED's red (blinking at the rate as before) and filled from black (DEPTH 0) to that red
// (DEPTH 1000); the bolt is filled from black (BIAS 0) to white (1000) and its edge goes from white to black, so that
// at BIAS 0 it is a white outline and at 1000 white with its black edge. (v0.1.3: BIAS brightened the bolt from grey.)
enum { BAND_LINE = 2 };                                    // the band's outline, px
static struct { int glow, heat; } flag = { 0, 0 };

static void flag_step(int led, int clip) {
    if (led) flag.glow = 256; else flag.glow = (flag.glow * 3) >> 2;
    if (clip > 0) flag.heat = 256; else flag.heat = (flag.heat * 7) >> 3;
}

static int w256(int v1000) { return (clamp_int(v1000, 0, 1000) * 16777) >> 16; }   // x 256 / 1000, no division

// v0.1.5 (Krikor 2026-12-17: the page drawn as the OP-1 draws, only what changes): the page holds its picture (base 33,
// op1f_page_hold) on the base's plain black page (op1f_page_stand_in with 0: no name to cover). Each frame describes
// what the page shows: the flag's four colours and four cells (left / right, top / bottom), each a label and a value
// (big numerals, the medium ones, the WAVE picture or the MIX bar). A frame the base drew whole is painted whole, as in
// v0.1.4; a held frame repaints only what differs from what its picture holds (the display has two pictures: a held
// one is two frames old): a cell cleared to black and painted again, the flag whole when the bolt's colours changed,
// or only its band (and the bolt's rows over it) when only the LED's glow or DEPTH changed. The pixels are the same as
// a whole frame's (glue_test: held against whole, frame by frame).
enum { CELL_TL = 0, CELL_TR = 1, CELL_BL = 2, CELL_BR = 3, CELLS = 4 };
enum { VALUE_BIG = 0, VALUE_MEDIUM = 1, VALUE_BAR = 3 };          // v0.1.7: no VALUE_WAVE (2): the wave is a logo
enum { CELL_SPLIT_Y = 104 };                               // the top cells above, the bottom cells below
// v0.1.6: tag, a small word beside the label (GPT_*, -1 none), and icon (GPI_*, -1 none) before it, in their colours.
// v0.1.7: logo, the LFO's wave (0..3) as a small picture after the label and its tag (-1 none), in logo_colour.
struct PageCell { int word; unsigned word_colour; int kind, n; unsigned colour, lit; int tag, icon, logo; unsigned tag_colour, icon_colour, logo_colour; char text[12]; };
struct PageLook { unsigned fill, lit, edge, bolt; PageCell cell[CELLS]; };
static struct { int valid; PageLook look; } pictures[2];   // what each of the display's pictures holds

static void cell_text(PageCell* c, const char* t) {
    u32 i = 0;
    for (; t[i] && i < sizeof c->text - 1; ++i) c->text[i] = t[i];
    for (; i < sizeof c->text; ++i) c->text[i] = 0;
}
static void cell_slot(PageCell* c, int word, unsigned word_colour, const char* text, unsigned colour) {
    c->word = word; c->word_colour = C(word_colour); c->kind = VALUE_BIG; c->n = 0; c->colour = C(colour); c->lit = 0;
    c->tag = -1; c->icon = -1; c->logo = -1; c->tag_colour = 0; c->icon_colour = 0; c->logo_colour = 0;
    cell_text(c, text);
}
static int cell_same(const PageCell* a, const PageCell* b) {
    if (a->word != b->word || a->word_colour != b->word_colour || a->kind != b->kind || a->n != b->n
        || a->colour != b->colour || a->lit != b->lit || a->tag != b->tag || a->icon != b->icon || a->logo != b->logo
        || a->tag_colour != b->tag_colour || a->icon_colour != b->icon_colour || a->logo_colour != b->logo_colour) return 0;
    for (u32 i = 0; i < sizeof a->text; ++i) if (a->text[i] != b->text[i]) return 0;
    return 1;
}
static void cell_paint(void* canvas, int at, const PageCell* c) {
    int right = at & 1, top = at < CELL_BL, x = right ? GPP_RIGHT_X : GPP_LEFT_X;
    int label_y = top ? GPP_TOP_LABEL_Y : GPP_LOW_LABEL_Y, value_y = top ? GPP_TOP_VALUE_Y : GPP_LOW_VALUE_Y;
    const GpWord* w = &GPP_WORD[c->word];
    op1f_paint_mask(canvas, right ? x - w->w : x, label_y + w->dy, w->w, w->h, w->cover, w->w, c->word_colour);
    if (c->tag >= 0 || c->icon >= 0) {                    // v0.1.6: [icon] tag, after a left label, before a right one
        enum { GAP = 6, ICON_GAP = 3 };
        int tw = c->tag >= 0 ? GPP_TAG[c->tag].w : 0, iw = c->icon >= 0 ? GPP_ICON + (c->tag >= 0 ? ICON_GAP : 0) : 0;
        int tx = right ? x - w->w - GAP - tw - iw : x + w->w + GAP;
        if (c->icon >= 0) op1f_paint_mask(canvas, tx, label_y + GPP_ICON_DY, GPP_ICON, GPP_ICON, GPP_ICON_PIC[c->icon], GPP_ICON, c->icon_colour);
        if (c->tag >= 0) { const GpWord* t = &GPP_TAG[c->tag];
            op1f_paint_mask(canvas, tx + iw, label_y + t->dy, t->w, t->h, t->cover, t->w, c->tag_colour); }
    }
    if (c->logo >= 0 && !right) {                         // v0.1.7: the wave's logo after a left label (and its tag)
        enum { LOGO_GAP = 8, TAG_GAP = 6 };                 // TAG_GAP: the tag's own gap above (GAP)
        int lx = x + w->w + LOGO_GAP + (c->tag >= 0 ? TAG_GAP + GPP_TAG[c->tag].w : 0);
        op1f_paint_mask(canvas, lx, label_y + w->dy + ((w->h - GPP_WAVE_H) >> 1), GPP_WAVE_W, GPP_WAVE_H, GPP_WAVE[c->logo], GPP_WAVE_W, c->logo_colour);
    }
    if (c->kind == VALUE_BAR) {                           // v0.1.7: upright lines left to right in the value's rows, to the right edge
        const int x0 = x - (GPP_BAR_LINES - 1) * GPP_BAR_PITCH - GPP_BAR_W;
        for (int i = 0; i < GPP_BAR_LINES; ++i)
            op1f_paint_box(canvas, x0 + i * GPP_BAR_PITCH, value_y + GPP_NUM_DY, GPP_BAR_W, GPP_NUM_H, i < c->n ? c->lit : c->colour);
    } else {
        int medium = c->kind == VALUE_MEDIUM;
        int dy = medium ? MEDIUM_DY : 0;
        int xx = x;
        if (right) {
            int wd = 0;
            for (u32 i = 0; c->text[i]; ++i) { const GpGlyph* g = medium ? mglyph_of(c->text[i]) : glyph_of(c->text[i]); if (g) wd += g->adv; }
            xx -= wd;
        }
        for (u32 i = 0; c->text[i]; ++i) {
            const GpGlyph* g = medium ? mglyph_of(c->text[i]) : glyph_of(c->text[i]);
            if (!g) continue;
            if (g->w) op1f_paint_mask(canvas, xx + g->dx, value_y + dy + g->dy, g->w, g->h, g->cover, g->w, c->colour);
            xx += g->adv;
        }
    }
}
static void cell_clear(void* canvas, int at) {
    int right = at & 1, top = at < CELL_BL;
    int x0 = right ? GPP_FLAG_X + GPP_FLAG_S : 0, x1 = right ? 480 : GPP_FLAG_X;
    op1f_paint_box(canvas, x0, top ? 0 : CELL_SPLIT_Y, x1 - x0, top ? CELL_SPLIT_Y : 224 - CELL_SPLIT_Y, BLACK);
}

// The flag: the band (DEPTH's fill and the LED's outline), then the bolt's edge and the bolt over it; `rows`: only
// the band's rows of the two masks (when only the band changed).
static void flag_paint_look(void* canvas, const PageLook* k, int band_only) {
    const int x = GPP_FLAG_X, y = GPP_FLAG_Y + GPP_BAND_Y0, w = GPP_FLAG_S, h = GPP_BAND_Y1 - GPP_BAND_Y0;
    op1f_paint_box(canvas, x, y, w, h, k->fill);
    op1f_paint_box(canvas, x, y, w, BAND_LINE, k->lit);
    op1f_paint_box(canvas, x, y + h - BAND_LINE, w, BAND_LINE, k->lit);
    op1f_paint_box(canvas, x, y, BAND_LINE, h, k->lit);
    op1f_paint_box(canvas, x + w - BAND_LINE, y, BAND_LINE, h, k->lit);
    int e0 = 0, e1 = GPP_EDGE_H, b0 = 0, b1 = GPP_BOLT_H;
    if (band_only) {
        e0 = clamp_int(GPP_BAND_Y0 - GPP_EDGE_Y, 0, GPP_EDGE_H); e1 = clamp_int(GPP_BAND_Y1 - GPP_EDGE_Y, 0, GPP_EDGE_H);
        b0 = clamp_int(GPP_BAND_Y0 - GPP_BOLT_Y, 0, GPP_BOLT_H); b1 = clamp_int(GPP_BAND_Y1 - GPP_BOLT_Y, 0, GPP_BOLT_H);
    }
    if (e1 > e0) op1f_paint_mask(canvas, GPP_FLAG_X + GPP_EDGE_X, GPP_FLAG_Y + GPP_EDGE_Y + e0, GPP_EDGE_W, e1 - e0,
                                 GPP_EDGE + e0 * GPP_EDGE_W, GPP_EDGE_W, k->edge);
    if (b1 > b0) op1f_paint_mask(canvas, GPP_FLAG_X + GPP_BOLT_X, GPP_FLAG_Y + GPP_BOLT_Y + b0, GPP_BOLT_W, b1 - b0,
                                 GPP_BOLT + b0 * GPP_BOLT_W, GPP_BOLT_W, k->bolt);
}

// What the page shows now (the flag's colours, the cells), from the knobs, the more values and the lamps.
static void page_look(PageLook* k, u32 where, u32 how, u32 shift) {
    int kv[KNOBS], m[MORE_COUNT];                         // filled one by one: an array's initialiser may become a memcpy
    char text[12];
    kv[KNOB_SPEED] = 3600; kv[KNOB_DEPTH] = 600; kv[KNOB_BIAS] = 700; kv[KNOB_MIX] = 1000;
    for (u32 i = 0; i < (u32)MORE_COUNT; ++i) m[i] = MORE_START[i];
    int have[KNOBS];
    for (u32 i = 0; i < (u32)KNOBS; ++i) have[i] = op1f_param_heard(&op1f_card_gristle, ASK, where, i, &kv[i]) == 0;
    for (u32 i = 0; i < (u32)MORE_COUNT; ++i) op1f_more_heard(&op1f_card_gristle, ASK, where, i, &m[i]);   // on failure: the start
    int off = (how & (u32)OP1F_SHOWN_OFF) != 0u;
    page_dim = off ? (int)DIM_OFF : 256;

    int led = 0, clip = 0;
    if (where < (u32)PLACES) {
        led = lamp_led[where];
        lamp_peak[where] = 0;                             // the peak since the last frame (not shown)
        clip = lamp_clip[where]; lamp_clip[where] = 0;
    }
    flag_step(off ? 0 : led, off ? 0 : clip);
    int depth = clamp_int(kv[KNOB_DEPTH], 0, 1000), bias = clamp_int(kv[KNOB_BIAS], 0, 1000);
    unsigned lit = blend(FLAG_DARK, FLAG_RED, flag.glow);
    int bw = w256(bias);
    k->fill = C(blend(BLACK, lit, w256(depth))); k->lit = C(lit);
    k->edge = C(blend(blend(BOLT_WHITE, BLACK, bw), FLAG_RED, flag.heat)); k->bolt = C(blend(BLACK, BOLT_WHITE, bw));
    int lock = m[MORE_LOCK] != 0;
    lock_shown = lock;

    {                                                     // v0.1.7: the rate on both pages (RATE, was SPEED)
        if (lock) {                                       // v0.1.4: the division that plays (a slower one past 39 Hz; 99 in WIDE)
            int div = where < (u32)PLACES && lamp_div[where] >= 0 ? lamp_div[where] : m[MORE_DIV];
            division_text(text, div, m[MORE_GROUP]);
            cell_slot(&k->cell[CELL_TL], GPW_SYNC, BLUE, text, blend(WHITE, FLAG_RED, flag.glow));
        } else {
            if (have[KNOB_SPEED]) hertz_text(text, (u32)gz_rate_hz100(kv[KNOB_SPEED], m[MORE_WIDE] != 0)); else text[0] = '-', text[1] = 0;
            cell_slot(&k->cell[CELL_TL], GPW_RATE, BLUE, text, blend(WHITE, FLAG_RED, flag.glow));
        }
        k->cell[CELL_TL].logo = clamp_int(m[MORE_WAVE], 0, 3); k->cell[CELL_TL].logo_colour = C(WHITE);     // the wave's logo, both pages (Krikor); shift + blue turns WAVE
    }
    if (!shift) {
        if (have[KNOB_BIAS]) volts_text(text, GZ_BIAS_V[clamp_int(kv[KNOB_BIAS], 0, 1000)]); else text[0] = '-', text[1] = 0;
        cell_slot(&k->cell[CELL_TR], GPW_BIAS, GREY, text, WHITE);                  // v0.1.4: the wiper's volts
        if (have[KNOB_DEPTH]) number_text(text, (u32)shown100(kv[KNOB_DEPTH])); else text[0] = '-', text[1] = 0;
        cell_slot(&k->cell[CELL_BL], GPW_DEPTH, OCHRE, text, WHITE);
        PageCell* c = &k->cell[CELL_BR];                  // MIX's bar
        int v = have[KNOB_MIX] ? shown100(kv[KNOB_MIX]) : 0;
        c->word = GPW_MIX; c->word_colour = C(RED); c->kind = VALUE_BAR;
        c->n = (clamp_int(v, 0, 100) * GPP_BAR_LINES * 656 + 32768) >> 16;          // x / 100 as x * 656 >> 16
        c->colour = C(DARK); c->lit = C(FLAG_RED); c->tag = -1; c->icon = -1; c->logo = -1; c->tag_colour = 0; c->icon_colour = 0; c->logo_colour = 0; cell_text(c, "");
    } else {
        PageCell* c;
        // v0.1.4: PHASE RST (beta: shift + grey's turns), heard while locked: white then, dark grey while free
        // v0.1.7: FREE or NOTES (an older sound's START / BARS read FREE)
        c = &k->cell[CELL_TR];
        c->word = GPW_PHASE_RST; c->word_colour = C(GREY); c->kind = VALUE_MEDIUM; c->n = 0;
        c->colour = C(lock ? WHITE : DIM_TEXT); c->lit = 0; c->tag = -1; c->icon = -1; c->logo = -1; c->tag_colour = 0; c->icon_colour = 0; c->logo_colour = 0;
        cell_text(c, m[MORE_PHASE] == GZ_PHASE_NOTE ? "NOTES" : "FREE");
        cell_slot(&k->cell[CELL_BL], GPW_MODE, OCHRE, m[MORE_MODE] ? "VCF" : "VCA", WHITE);
        db_text(text, drive_tenths_db(m[MORE_DRIVE]));                             // v0.1.6: DRIVE again, in dB
        cell_slot(&k->cell[CELL_BR], GPW_DRIVE, RED, text, WHITE);
    }
    // v0.1.6: the tags, on both pages (the clicks are made with shift held): WIDE beside RATE / SYNC (v0.1.7: label-sized); the INPUT
    // mode and the live input's icon beside MIX / DRIVE (a red crossed socket while no mic or line input is open)
    if (m[MORE_WIDE]) { k->cell[CELL_TL].tag = GPT_WIDE; k->cell[CELL_TL].tag_colour = C(WHITE); }
    int input = clamp_int(m[MORE_INPUT], 0, INPUT_MODES - 1);
    if (input != INPUT_NORMAL) {
        PageCell* c = &k->cell[CELL_BR];
        int heard = where < (u32)PLACES && lamp_seen[where] ? lamp_heard[where] : (live_input() ? (int)HEARD_INPUT : (int)HEARD_NO_INPUT);
        c->tag = input == INPUT_ALONE ? GPT_INPUT : GPT_IN_SIG;
        if (heard == HEARD_NO_INPUT) { c->icon = GPI_CLOSED; c->icon_colour = C(RED); c->tag_colour = C(DIM_TEXT); }
        else { u32 kind = GZ_INPUT_KIND; c->icon = kind == 1u ? GPI_LINE : (GZ_HEADSET ? GPI_HEADSET : GPI_MIC); c->icon_colour = C(WHITE); c->tag_colour = C(WHITE); }
    }
    page_dim = 256;
}

// Paints the page into this frame's canvas: whole (`held` 0) or what differs from what picture `pic` holds.
static void paint(void* canvas, u32 where, u32 how, u32 shift, u32 held, u32 pic) {
    PageLook k;
    page_look(&k, where, how, shift);
    pic &= 1u;
    PageLook* had = &pictures[pic].look;
    if (!held || !pictures[pic].valid) {
        // the base's blank page writes an ask's name at the top centre, down to row 32, until a stand-in is set:
        // covered, as The Ring's page
        op1f_paint_box(canvas, 0, 0, 480, 36, BLACK);
        flag_paint_look(canvas, &k, 0);
        for (int c = 0; c < CELLS; ++c) cell_paint(canvas, c, &k.cell[c]);
    } else {
        if (k.edge != had->edge || k.bolt != had->bolt) {
            op1f_paint_box(canvas, GPP_FLAG_X, GPP_FLAG_Y, GPP_FLAG_S, GPP_FLAG_S, BLACK);
            flag_paint_look(canvas, &k, 0);
        } else if (k.fill != had->fill || k.lit != had->lit) flag_paint_look(canvas, &k, 1);
        for (int c = 0; c < CELLS; ++c) {
            if (cell_same(&k.cell[c], &had->cell[c])) continue;
            cell_clear(canvas, c);
            cell_paint(canvas, c, &k.cell[c]);
        }
    }
    const int* from = (const int*)&k; int* to = (int*)had;   // word by word (a struct copy could become a memcpy)
    for (u32 i = 0; i < (u32)(sizeof k / sizeof(int)); ++i) to[i] = from[i];
    pictures[pic].valid = 1;
}

static struct { u32 said, lines; } page;

static void say_page(u32 how, u32 where) {
    u32 up = how & (u32)OP1F_SHOWN_UP, off = how & (u32)OP1F_SHOWN_OFF;
    u32 said = up ? (up | off | ((where & 127u) << 4)) : 0u;
    if (said == page.said) return;
    page.said = said;
    if (++page.lines > 16u) return;
    if (up) op1f_log(3, LOG_FILE, 1, "gristle: its page is on the screen for place %u, switched %s", where, off ? "off" : "on");
    else op1f_log(3, LOG_FILE, 2, "gristle: its page is no longer on the screen");
}

static u32 started;
static int stand_in_set;                                   // v0.1.5: op1f_page_stand_in taken (once)

extern "C" void gristle_frame(const Op1fFrame* now) OP1F_NAMED("gristle_frame");
extern "C" void gristle_frame(const Op1fFrame* now) {
    if (!started) {
        started = 1;
        op1f_log(3, LOG_FILE, 3, "gristle: version 8 ready (Gristleizer v0.1.7 BETA by Krikor: RATE WIDE, DRIVE +-12 dB, the level cap +9 dB, INPUT modes (OS 1.7.3's input block), PHASE RST FREE / NOTES; base 33's mark %u, %u bytes of state a place)", op1f_hold_1, (u32)sizeof(GzState));
    }
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    u32 how = shown_how, where = shown_where;
    say_page(how, where);
    if (!(how & (u32)OP1F_SHOWN_UP)) {
        for (u32 i = 0; i < (u32)KNOBS; ++i) used[i] = turned[i];   // turns made elsewhere are not ours
        for (u32 k = 0; k < (u32)SPINS; ++k) spin_used[k] = spin_turned[k];
        for (u32 c = 0; c < (u32)CLICKS; ++c) click_used[c] = clicked[c];
        return;
    }
    apply_controls(where);
    apply_spins(where, now->ms);
    apply_clicks(where);
    if (now->page == &op1f_card_gristle && now->canvas != 0) {
        if (!stand_in_set) stand_in_set = op1f_page_stand_in(&op1f_card_gristle, ASK, 0);   // the base's plain black page
        op1f_page_hold(&op1f_card_gristle, 0);              // v0.1.5: the next frame keeps this picture
        paint(now->canvas, where, how, now->shift, op1f_frame_held(now), op1f_frame_picture(now));
    }
}
