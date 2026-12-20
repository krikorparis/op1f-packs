// ringmod: an emulation of the Moog MF-102 ring modulator (PCB 11-330D) as an effect of the unit's own lists, through
// levels 8 and 10 of the base and base 65's more values (module/build_r6e_card.h). It changes no place of the firmware.
// The sound itself is ringmod_dsp.h; this file is the card's functions and the page (pictures: ringmod_page.h).
//
// v0.15 BETA by Krikor (2026-12-20): RANGE NOTE, fourth on the grey click (+LO / LO / HI / NOTE): the carrier follows
// the lowest synth note held (released: the next lowest; none held: the last), times a ratio stepped by grey turns,
// a detent a step: /4 /3 /2 x1 .. x8 (start x1). AMOUNT's LFO still sweeps it (AMOUNT 0: in tune). More value 10 =
// the ratio. The other ranges sound as v0.14c's. README.md, "v0.15", has the rest.
//
// v0.14c (Krikor 2026-12-20): the top left the same with or without shift: "LFO" (no "RATE"), the LFO's wave, a quaver
// and a phase sign lit while PHASE RST is MIDI NOTE (shift + blue click), dim while FREE; under them the rate (or the
// division while locked). The shift page's PHASE RST text is gone. The sound untouched.
//
// v0.14b (Krikor 2026-12-20): the carrier's wave on shift + grey turns (clockwise triangle, back sine), no longer on
// shift + grey click (left to the unit); with shift held the top right shows what it shows without (FREQ, its wave,
// RANGE small) in place of RANGE alone.
//
// v0.14 BETA by Krikor (2026-12-20, after his test of v0.13): the carrier's wave is triangle (the start) or sine, on
// shift + grey click; the grey click steps RANGE +LO / LO / HI, written small beside the carrier's wave over FREQ;
// the carrier's square, RANGE SYNC and PHASE RST's grid of the tempo are gone; PHASE RST is FREE or MIDI NOTE again,
// on shift + blue click, and the LFO's wave (sine, triangle, square) is on shift + blue turns again. The page reads
// its more values once a frame and paints the iris as v0.12 did (the unit's log: v0.13's frame call took ~2.5 ms
// more than v0.12's). The rest is v0.13's. README.md, "v0.14", has the rest.
//
// v0.13 BETA by Krikor (2026-12-20): SOURCE on shift + red click (normal, input as carrier, input x wave, input +
// signal x wave, signal as carrier); the carrier's wave on the grey click and the LFO's on shift + blue click (sine,
// triangle, square, from the circuit); RANGE +LO / LO / HI / SYNC on shift + grey (SYNC: grey turns step the tempo's
// divisions, shift + grey click its group); PHASE RST on shift + blue turns (8 settings, locked or free LFO); the eye
// follows the audio and takes the carrier's frequency as its colour. README.md, "v0.13", has the rest. The text
// below is older: where it says otherwise, v0.13's map above holds.
//
// v0.11 BETA by Krikor (2026-12-15, for the beta testers): the LFO locked to the unit's tempo. A click of the blue knob
// (key 54) locks it or frees it; locked, LFO RATE's turns step the divisions (1 bar .. 1/64, a detent a division,
// clockwise faster), a click of the ochre knob (key 55, only while locked) steps the group (normal, dotted, triplet),
// and shift + a click of the blue knob sets PHASE RST, FREE or NOTES (the cycle starts again at each note begun). All
// four kept with the sound as more values, after the five of v0.10. LFO RATE and FREQ shown with Hz (kHz from 1 kHz),
// the division while locked; DRIVE shown in dB (the drive stage's own gain, 0 to +30.7 dB) in place of its bar.
//
// What the owner meets (v0.10, "The Ring"; the sound is v0.3's, with DRIVE's gain taken back before the clipper):
//   `the ring` in the unit's lists of effects (a sound's shift and T3; the master's on the mixer). It stands on the
//   unit's `punch`: a sound saved with it keeps punch's name and knobs, switched off, and plays dry without the pack.
//   Stereo: each side is processed; the right carrier can run OFFSET behind the left.
//   The four knobs, which the unit's LFOs may move too (v0.10: back to v0.7's order, Krikor: MIX on red, bottom
//   right, as the unit's own effects):
//     lfo rate   blue    the LFO, 0..1000 over 0.1-25 Hz, exponential                        page: top left
//     amount     ochre   how far the LFO sweeps the carrier: up to 3 octaves (+/-1.5)       page: bottom left
//     frequency  grey    the carrier, 0..8000 over 0.6-80 Hz (LO) or 30 Hz-4 kHz (HI), about a cent a step   page:
//                        top right. On the page the pack turns it itself (v0.8): a slow turn moves 5 steps a
//                        detent, a fast one up to 200 (FREQ_STEP, by the detents of the last 100 ms)
//     mix        red     0 dry .. 100 ring-modulated, through the hardware's current-steering law   page: bottom right (bar)
//   On its page, shift and a knob (kept with the sound as more values; an LFO layer may move them too):
//     shift + blue   wave    the LFO's sine / square
//     shift + ochre  offset  0..100: the right carrier's phase behind the left, 0 to 90 degrees (v0.8; before, up to
//                            180, where a mono sum of the two sides cancels)
//     shift + grey   range   LO / HI
//     shift + red    drive   0..100: the input stage's gain, 0 to +30.7 dB, and its clipping; the gain is taken back
//                            before the output clipper so that a typical signal gets at most 6 dB louder (v0.7)
//   A click of the grey knob on the page (key 56; v0.8-v0.9 the red one, key 57, seen working on the unit): the
//   carrier's source, INT (the oscillator) or EXT (the unit's live input: the mic, the headset's mic or line in only,
//   v0.10), kept with the sound as the fifth more value.
//   No OUTPUT control: a fixed soft clipper at the output (ringmod_dsp.h, rm_soft_clip) keeps every sample below full
//   scale.
//
// The live input (EXT) is read from the unit's memory where OS 1.7.3 keeps its input block. The base offers no way
// to it; the places come from the pack `loopback` (github.com/seajaysec/loopback-op1f), which reads the same block on
// OS 1.7.3. This pack is built against OS 1.7.3 only (profiles/op1f-1.7.3.json), so the places are that OS's.
// What is known of them (loopback's code, not a document):
//   0x119025a0  the input block: 64 frames, left and right interleaved, Q1.31, the source the input screen selects
//   0x11902e44  the input's route: loopback reads the block only while it is 0. Not used since v0.10: Krikor's log
//               of 2026-12-14 14:41 shows it at 2 with the mic selected (after radio had been) while the block held
//               the mic's sound (peaks up to 11832 of 32767), so it does not say whether the block is live. Logged.
//   0x11902e48  the input's kind (read by the pack mictrig, native/device.hpp): 0 mic, 1 line in, 2 radio, 3 USB,
//               4 resampling; with 0, byte 0x8490cc92 not 0 means the headset's mic. v0.10: the block is the carrier
//               only for 0 and 1 (Krikor: the radio is messy; mic and line only); otherwise the oscillator plays and
//               the page shows a crossed socket.
// Not yet known: whether the block is this block's or the one before (64 frames, 1.5 ms, either way). The unit's own
// monitoring of the input (heard dry beside the effect) is the firmware's: the pack cannot mute it.
//
// The threads: `process` runs on the audio thread and touches only its block, its working memory, the input block
// (read) and three words per place for the page. The input function only counts turns and clicks, and notes a key
// it does not know (to find the unit's mic key). The frame function reads the counts, sets the more values, logs and
// paints. Nothing logs from the audio thread.

#include "build_r6e_card.h"
#define RM_ASM                                            // v0.12: the sound's passes by hand in Blackfin assembly
#include "ringmod_dsp.h"                                  // (ringmod_chan_bfin.h, gen_rm.py), the same to the bit
#include "ringmod_page.h"

typedef unsigned int u32;

// The knobs (the base's parameter numbers: 0 blue, 1 ochre, 2 grey, 3 red) and the more values (the same: shift + a knob
// sets the more value of its number). v0.10: back to v0.7's order, FREQ on grey, MIX on red. The encoders' clicks are
// keys 54 to 57 in the knobs' order (base.md); the red one's, 57, reached the pack on the unit (v0.8 log), so the
// grey one's is 56.
enum { ASK = 0, BLOCK_LEVEL_8 = 44, FRAME_LEVEL_4 = 40, INPUT_LEVEL_2 = 36, KNOBS = 4, PLACES = 96, STEP = 1024,
       KEY_CLICK_RATE = 54, KEY_CLICK_AMOUNT = 55, KEY_CLICK_FREQ = 56, KEY_CLICK_MIX = 57 };
enum { KNOB_RATE = 0, KNOB_AMOUNT = 1, KNOB_FREQ = 2, KNOB_MIX = 3 };
// The more values, in the order the recipe declares them: never moved, new ones only at the end (v0.11: the lock's).
// v0.13: SOURCE 0..4 (v0.12's INT, EXT keep 0, 1), WAVE 0..2 (sine, square, triangle), RANGE 0..2 (LO, HI, SLOW),
// PHASE 0..7, RANGE also 3 (SYNC); the carrier's wave, and SYNC's division and group, at the end. v0.14: PHASE 0..1
// again, RANGE 0..2, the carrier's wave 0..1 (triangle the start); 10 and 11 kept in their places and not used (a sound
// keeps its more values by number), the recipe's "unused 10", "unused 11".
enum { MORE_WAVE = 0, MORE_OFFSET = 1, MORE_RANGE = 2, MORE_DRIVE = 3, MORE_SOURCE = 4,
       MORE_LOCK = 5, MORE_DIV = 6, MORE_GROUP = 7, MORE_PHASE = 8,
       MORE_CWAVE = 9, MORE_RATIO = 10, MORE_UNUSED_11 = 11, MORE_COUNT = 12 };   // v0.15: 10 RANGE NOTE's ratio
enum { SOURCE_INT = 0, SOURCE_EXT = 1, HEARD_INT = 0, HEARD_EXT = 1, HEARD_NO_INPUT = 2 };
static_assert(sizeof(RmState) <= 1024, "the state fits the working memory the recipe asks for");

extern "C" const Op1fCard op1f_card_ringmod OP1F_NAMED("op1f_card_ringmod");

// wave sine, offset 0, range HI, drive 30, INT; v0.11: free, 1/4, normal, PHASE RST FREE; v0.14: the carrier's
// triangle (Krikor), 10 and 11 not used
static const int MORE_START[MORE_COUNT] = { 0, 0, 1, 30, SOURCE_INT, 0, RM_DIV_START, RM_GROUP_NORMAL, RM_PHASE_FREE,
                                            RM_CWAVE_TRI, RM_RATIO_START, 0 };
static const int MORE_HIGH[MORE_COUNT] = { 2, RM_OFFSET_TOP, RM_RANGES - 1, 100, RM_SOURCES - 1, 1, RM_DIVS - 1, RM_GROUPS - 1,
                                           RM_PHASES - 1, 1, RM_RATIOS - 1, 1 };
// v0.13: the order clicks and turns step through (the stored values keep v0.12's meanings)
static const int RANGE_ORDER[RM_RANGES] = { RM_RANGE_SLOW, RM_RANGE_LO, RM_RANGE_HI, RM_RANGE_NOTE };   // grey clicks (v0.15: NOTE last)
static const int LFO_WAVE_ORDER[3] = { RM_WAVE_SINE, RM_WAVE_TRI, RM_WAVE_SQUARE };      // shift + blue turns (v0.14)
static const int SOURCE_NEXT[RM_SOURCES] = { RM_SRC_IN_CARRIER, RM_SRC_IN_X_WAVE, RM_SRC_IN_SIG_X_WAVE,
                                             RM_SRC_SIG_CARRIER, RM_SRC_NORMAL };       // shift + red clicks

// FREQ's steps a detent on the page (v0.8), by how many detents the knob turned in the last FREQ_WINDOW ms, this one
// included: slow, about 5 cents a detent; fast, up to two semitones. FREQ_STEP[n] for n detents (the last for more).
enum { FREQ_WINDOW = 100, FREQ_SPEEDS = 12, FREQ_HISTORY = 8 };
static const int FREQ_STEP[FREQ_SPEEDS] = { 5, 5, 10, 20, 20, 40, 40, 80, 80, 120, 160, 200 };

// ---------------------------------------------------------------- the unit's live input (OS 1.7.3)

#ifndef RM_INPUT_ROUTE                                        // a computer test points these at words of its own
#define RM_INPUT_ROUTE (*(const volatile u32*)0x11902e44u)
#define RM_INPUT_BLOCK ((const int*)0x119025a0u)
#endif
#ifndef RM_INPUT_KIND
#define RM_INPUT_KIND (*(const volatile u32*)0x11902e48u)
#define RM_HEADSET (*(const volatile unsigned char*)0x8490cc92u)
#endif

static inline const int* live_input() {
    if (RM_INPUT_KIND > 1u) return 0;                     // v0.10: the mic (and the headset's) and line in only
    return RM_INPUT_BLOCK;
}

// ---------------------------------------------------------------- the sound, on the audio thread

// What each place's page shows of the sound: written by `process`, read by the frame function, single words.
static volatile int lamp_peak[PLACES];
static volatile int lamp_lfo[PLACES];
static volatile int heard[PLACES];          // HEARD_INT, HEARD_EXT or HEARD_NO_INPUT
static volatile int lamp_hit[PLACES];       // v0.9: the drive stage's peak since the frame last read it (the lightning)
static volatile int ext_peak[PLACES];       // v0.9: the live input block's peak (Q15) while EXT is asked, read even when
                                            // its route word is not 0: a test for the log (is the radio's sound there?)
static volatile int freq_heard[PLACES];     // v0.9: the FREQ value the sound last got (the log's latency test)
static volatile int lamp_div[PLACES];       // v0.11: the division that plays while locked, else -1
static volatile int lamp_seen[PLACES];      // v0.11: 1 once a block ran at that place
static volatile int lamp_cinc[PLACES];      // v0.13: the carrier's phase step and phase at the last block (the eye)
static volatile int lamp_cphase[PLACES];
static volatile int lamp_side[PLACES][2];   // v0.13: each side's drive-stage peak since the frame last read it (the eye)

// v0.11: the notes begun on each instrument (the notes heard: any thread), for PHASE RST's NOTES.
static volatile u32 notes_begun[2];

extern "C" void ringmod_note(const Op1fNote* event) OP1F_NAMED("ringmod_note");
// v0.15: the synth's notes held, a bit a note (an upper bound: the base may end notes without telling; the frame
// clears them when the unit's mode changes), and a count of changes; the last lowest note is kept (RANGE NOTE holds it).
static volatile u32 held[4];
static volatile u32 held_changed;
extern "C" void ringmod_note(const Op1fNote* event) {
    if (event->bytes < 24u || event->host > 1u) return;
    if (event->what == (u32)OP1F_NOTE_BEGINS) notes_begun[event->host] = notes_begun[event->host] + 1u;
    if (event->host != 0u || event->note > 127u) return;  // RANGE NOTE: the synth's notes only (Krikor)
    u32 w = event->note >> 5, bit = 1u << (event->note & 31u);
    if (event->what == (u32)OP1F_NOTE_BEGINS) held[w] = held[w] | bit;
    else if (event->what == (u32)OP1F_NOTE_ENDS) held[w] = held[w] & ~bit;
    held_changed = held_changed + 1u;
}

// The lowest synth note held, or the last one (-1: none heard yet); its carrier step for a ratio, worked out again only
// when the note or the ratio changes (audio thread).
static int last_note = -1;
static u32 note_seen = ~0u, note_key = ~0u, note_step;
static u32 note_inc_for(int ratio) {
    u32 ch = held_changed;
    if (ch != note_seen) {
        note_seen = ch;
        for (u32 i = 0; i < 4u; ++i) {
            u32 x = held[i];
            if (!x) continue;
            int b = 0;
            if (!(x & 0xffffu)) { x >>= 16; b += 16; }
            if (!(x & 0xffu)) { x >>= 8; b += 8; }
            if (!(x & 0xfu)) { x >>= 4; b += 4; }
            if (!(x & 0x3u)) { x >>= 2; b += 2; }
            if (!(x & 0x1u)) b += 1;
            last_note = (int)(i * 32u) + b;
            break;
        }
    }
    if (last_note < 0) return 0u;
    u32 key = (u32)last_note | ((u32)ratio << 8);
    if (key != note_key) { note_key = key; note_step = rm_note_inc(last_note, ratio); }
    return note_step;
}

// The instrument a place belongs to: the synth's slots 0..7, the drum's 8..15; the master and a pack's run hear both.
static u32 notes_of(u32 place) {
    if (place < (u32)OP1F_PLACE_DRUM) return notes_begun[0];
    if (place < (u32)OP1F_PLACE_MASTER) return notes_begun[1];
    return notes_begun[0] + notes_begun[1];
}

extern "C" void ringmod_process(const Op1fEffectBlock* now) OP1F_NAMED("ringmod_process");
extern "C" void ringmod_process(const Op1fEffectBlock* now) {
    if (now->bytes < (u32)BLOCK_LEVEL_8 || now->state == 0) return;   // no memory: the sound goes by dry
    RmState* s = (RmState*)now->state;
    unsigned count = 0;
    const int* more = op1f_more_of_effect(now, &count);
    int m[MORE_COUNT];
    for (u32 i = 0; i < (u32)MORE_COUNT; ++i) m[i] = more && count > i ? more[i] : MORE_START[i];
    RmValues v;
    v.freq = now->values[KNOB_FREQ];
    v.mix = now->values[KNOB_MIX];
    v.rate = now->values[KNOB_RATE];
    v.amount = now->values[KNOB_AMOUNT];
    v.range = m[MORE_RANGE];
    v.drive = m[MORE_DRIVE];
    v.wave = m[MORE_WAVE];
    v.offset = m[MORE_OFFSET];
    v.cwave = m[MORE_CWAVE];
    v.source = m[MORE_SOURCE];
    v.note_inc = m[MORE_RANGE] == RM_RANGE_NOTE ? note_inc_for(rm_clamp(m[MORE_RATIO], 0, RM_RATIOS - 1)) : 0u;   // v0.15
    const int* ext = 0;
    int how = HEARD_INT;
    if (m[MORE_SOURCE] != RM_SRC_NORMAL) {                // v0.13: every source but NORMAL needs the live input
        ext = live_input();
        how = ext ? HEARD_EXT : HEARD_NO_INPUT;
        if (now->place < (u32)PLACES) {                   // v0.9: what the block holds, used or not (64 stereo frames)
            const int* blk = RM_INPUT_BLOCK;
            int pk = 0;
            for (u32 i = 0; i < 128u; ++i) { int a = blk[i] >> 16; a = a < 0 ? -a : a; if (a > pk) pk = a; }
            ext_peak[now->place] = pk;
        }
    }
    RmClock c;                                            // v0.11: the clock lock
    c.lock = m[MORE_LOCK]; c.div = m[MORE_DIV]; c.group = m[MORE_GROUP]; c.phase = m[MORE_PHASE];
    c.period = now->period; c.notes = notes_of(now->place);
    if (now->fresh) rm_start(s, &v);
    rm_block_clock(s, now->left, now->right, now->frames, &v, ext, &c);
    if (now->place < (u32)PLACES) {
        lamp_peak[now->place] = s->peak;
        if (s->hit > lamp_hit[now->place]) lamp_hit[now->place] = s->hit;
        freq_heard[now->place] = v.freq;
        lamp_lfo[now->place] = s->lfo;
        heard[now->place] = how;
        lamp_div[now->place] = s->lk_on ? s->lk_div : -1;
        lamp_cinc[now->place] = (int)s->c_inc;                    // v0.13: the carrier as it plays (the eye's colour)
        lamp_cphase[now->place] = (int)s->c_phase;
        if (s->peak_side[0] > lamp_side[now->place][0]) lamp_side[now->place][0] = s->peak_side[0];
        if (s->peak_side[1] > lamp_side[now->place][1]) lamp_side[now->place][1] = s->peak_side[1];
        lamp_seen[now->place] = 1;
    }
}

// ---------------------------------------------------------------- the knobs and keys on the page

static volatile u32 shown_where, shown_how;

extern "C" void ringmod_shown(unsigned where, unsigned how) OP1F_NAMED("ringmod_shown");
extern "C" void ringmod_shown(unsigned where, unsigned how) {
    shown_where = where;
    shown_how = how;
}

// Counts written by the input function only, and what of them the frame function has used, so that neither loses
// the other's work: shift turns of each knob, turns of the red knob without shift (FREQ, v0.8), and clicks of the red
// knob.
static volatile int turned[KNOBS];
static int used[KNOBS];
static volatile int freq_turned;
static int freq_used;
// v0.11: LFO RATE's turns while locked (divisions), and the clicks of the blue and ochre knobs; lock_shown is the
// shown place's lock as the frame function last read it (the input function takes blue turns and ochre clicks only
// while it is 1).
static volatile int div_turned;
static int div_used;
// v0.14 (Krikor 2026-12-20): the clicks the page takes, each counted apart:
//   blue        the LFO's lock                 shift + blue    PHASE RST: FREE / MIDI NOTE (as v0.11-v0.12)
//   ochre       the LFO's group (LFO locked)   shift + ochre   the unit's (not taken)
//   grey        RANGE: +LO, LO, HI, round      shift + grey    the unit's (v0.14b: the carrier's wave on shift + grey turns)
//   red         the unit's (not taken)         shift + red     SOURCE
enum { CLICK_LOCK = 0, CLICK_PHASE = 1, CLICK_GROUP = 2, CLICK_RANGE = 3, CLICK_CWAVE = 4, CLICK_SOURCE = 5, CLICKS = 6 };
static volatile int clicked[CLICKS];
static int click_used[CLICKS];
static volatile int lock_shown;                           // the shown place's LFO lock, as the frame function last read it
static volatile int note_shown;                           // v0.15: its RANGE is NOTE: grey turns step the ratio
static volatile int ratio_turned;
static int ratio_used;
static volatile u32 took_down;                            // the click keys whose down the page took, a bit each (key - 54)

// Keys the page does not know, for finding the unit's mic key (its number is not in the base's documents): the
// input function notes the last one, the frame function logs it. The key still goes on to the unit.
static volatile u32 strange_key, strange_count;

static int known_key(u32 key) {
    return key <= 11u || (key >= 13u && key <= 53u) || (key >= 54u && key <= 57u) || (key >= 61u && key <= 64u);
}

extern "C" int ringmod_input(const Op1fInput* event) OP1F_NAMED("ringmod_input");
extern "C" int ringmod_input(const Op1fInput* event) {
    if (event->bytes < (u32)INPUT_LEVEL_2 || !event->mine) return 0;
    if (event->what == (u32)OP1F_TURN) {
        if (event->key >= (u32)KNOBS) return 0;
        if (!event->shift) {
            if (event->key == (u32)KNOB_RATE && lock_shown) { div_turned += event->turn; return 1; }   // v0.11: divisions
            if (event->key != (u32)KNOB_FREQ) return 0;   // the unit turns the other three
            if (note_shown) { ratio_turned += event->turn; return 1; }   // v0.15: RANGE NOTE's ratio
            freq_turned += event->turn;                   // FREQ: ours, with steps by the turn's speed (v0.8)
            return 1;
        }
        turned[event->key] += event->turn;
        return 1;                                         // shift + a knob on this page is ours
    }
    if (event->key < (u32)KEY_CLICK_RATE || event->key > (u32)KEY_CLICK_MIX) {
        if ((event->what == (u32)OP1F_DOWN || event->what == (u32)OP1F_DOWN_SHIFT) && !known_key(event->key)) {
            strange_key = event->key;
            strange_count = strange_count + 1u;
        }
        return 0;
    }
    u32 bit = 1u << (event->key - (u32)KEY_CLICK_RATE);
    if (event->what == (u32)OP1F_UP) {                    // the up of a down the page took
        if (!(took_down & bit)) return 0;
        took_down = took_down & ~bit;
        return 1;
    }
    if (event->what != (u32)OP1F_DOWN && event->what != (u32)OP1F_DOWN_SHIFT) return 0;
    int shifted = event->what == (u32)OP1F_DOWN_SHIFT || event->shift;
    int c = -1;
    if (event->key == (u32)KEY_CLICK_RATE) c = shifted ? CLICK_PHASE : CLICK_LOCK;
    else if (event->key == (u32)KEY_CLICK_AMOUNT) c = shifted ? -1 : (lock_shown ? CLICK_GROUP : -1);
    else if (event->key == (u32)KEY_CLICK_FREQ) c = shifted ? -1 : CLICK_RANGE;   // v0.14b: shift + grey click the unit's
    else if (shifted) c = CLICK_SOURCE;                   // red: shift + click only; its plain click stays the unit's
    if (c < 0) return 0;
    clicked[c] = clicked[c] + 1;
    took_down = took_down | bit;
    return 1;
}

static const char LOG_FILE[] = "op1f/ringmod.cpp";        // the log shows "ringmod"

static int clamp_int(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

// FREQ turned on the page (v0.8): each detent moves FREQ_STEP[n] steps, n the detents of the last FREQ_WINDOW ms in
// the same direction (this frame's included), so a slow turn is fine and a fast one covers the range in a few turns.
static struct { u32 ms[FREQ_HISTORY]; int n[FREQ_HISTORY]; u32 at; } spin;
static struct { int target; u32 ms, armed, said; } lat;
static int freq_set[PLACES];                              // FREQ as the pack last set it, a place each (v0.10)

static int freq_speed(u32 ms, int detents) {
    int dir = detents > 0 ? 1 : -1, n = detents * dir;
    for (u32 i = 0; i < (u32)FREQ_HISTORY; ++i) {
        int k = spin.n[i];
        if (k == 0 || (k > 0) != (dir > 0) || ms - spin.ms[i] > (u32)FREQ_WINDOW) continue;
        n += k * dir;
    }
    spin.ms[spin.at] = ms; spin.n[spin.at] = detents;
    spin.at = (spin.at + 1u) & (u32)(FREQ_HISTORY - 1);
    return n;
}

static void apply_freq(u32 where, u32 ms) {
    int delta = freq_turned - freq_used;
    int detents = delta / STEP;                           // STEP is a power of two: a shift, not a division
    if (detents == 0) return;
    freq_used += detents * STEP;
    int n = freq_speed(ms, detents);
    int step = FREQ_STEP[n < FREQ_SPEEDS ? n : FREQ_SPEEDS - 1];
    int value = 0;
    if (op1f_param_get(&op1f_card_ringmod, ASK, where, KNOB_FREQ, &value) != 0) return;
    // the value comes back through the stock knob's word and may be a step off what was set (v0.9 log: 2302 set,
    // 2301 read): go on from what the pack set while the two agree within 2 steps, so slow turns stay even
    if (where < (u32)PLACES && value - freq_set[where] <= 2 && freq_set[where] - value <= 2) value = freq_set[where];
    int to = clamp_int(value + detents * step, 0, RM_FREQ_TOP);
    if (where < (u32)PLACES) freq_set[where] = to;
    op1f_param_set(&op1f_card_ringmod, ASK, where, KNOB_FREQ, to);
    lat.target = to; lat.ms = ms; lat.armed = 1;
}

// v0.9, a test for the log (Krikor hears FREQ late): how long after the pack sets FREQ the sound gets that value. The
// first 6 and every one over 40 ms are logged (32 lines at most). An LFO on FREQ makes the values differ: then the
// line says it was not heard.
static void check_latency(u32 where, u32 ms) {
    if (!lat.armed || where >= (u32)PLACES) return;
    int h = freq_heard[where];
    u32 late = ms - lat.ms;
    if (h - lat.target <= 2 && lat.target - h <= 2) {   // within the knob word's rounding
        lat.armed = 0;
        if ((lat.said < 6u || late > 40u) && lat.said < 32u) {
            ++lat.said;
            op1f_log(3, LOG_FILE, 6, "ringmod: FREQ %d reached the sound %u ms after the pack set it", lat.target, late);
        }
    } else if (late > 3000u) {
        lat.armed = 0;
        if (lat.said < 32u) {
            ++lat.said;
            op1f_log(3, LOG_FILE, 6, "ringmod: FREQ %d not reached by the sound 3 s after the pack set it (the sound has %d; "
                     "no note playing, or an LFO on FREQ?)", lat.target, h);
        }
    }
}

// v0.11: the lock's controls since the last frame (each click counts once, however many came; turns a division a
// detent, clockwise faster), with a log line for each of the first 24 (the beta's log: did the click reach the pack?).
static u32 lock_said;
static void say_lock(const char* what, int value) {
    if (++lock_said <= 48u) op1f_log(3, LOG_FILE, 7, "ringmod: %s -> %d", what, value);
}
static int place_in(const int* order, int n, int value) { for (int i = 0; i < n; ++i) if (order[i] == value) return i; return 0; }
// A click counted since the last frame (each counts once, however many came)?
static int click_new(int c) { if (clicked[c] == click_used[c]) return 0; click_used[c] = clicked[c]; return 1; }

// v0.14: the frame's more values, read once a frame by op1f_more_heard (the unit's log: v0.13's frame call took about
// 2.5 ms more than v0.12's, and the frame read up to 4 values by op1f_more_get and 12 by op1f_more_heard again in the
// page). op1f_more_get is only asked when a click or a turn changes a value; what is set goes into these too.
static int fm[MORE_COUNT];
static int more_change(u32 where, int i, int* value) {
    if (op1f_more_get(&op1f_card_ringmod, ASK, where, (unsigned)i, value) != 0) return 0;
    return 1;
}
static void more_to(u32 where, int i, int value) {
    op1f_more_set(&op1f_card_ringmod, ASK, where, (unsigned)i, value);
    fm[i] = value;
}

static void apply_lock(u32 where) {
    int value = 0;
    if (click_new(CLICK_LOCK) && more_change(where, MORE_LOCK, &value)) {
        more_to(where, MORE_LOCK, value ? 0 : 1);
        say_lock("blue click: LFO lock (1 locked to the tempo, 0 free)", value ? 0 : 1);
    }
    if (click_new(CLICK_PHASE) && more_change(where, MORE_PHASE, &value)) {      // v0.14: FREE / MIDI NOTE, as v0.12
        int to = value ? RM_PHASE_FREE : RM_PHASE_NOTES;
        more_to(where, MORE_PHASE, to);
        say_lock("shift + blue click: PHASE RST (0 free, 1 MIDI note)", to);
    }
    int locked = fm[MORE_LOCK] != 0;
    if (click_new(CLICK_GROUP) && locked && more_change(where, MORE_GROUP, &value)) {
        int to = value >= RM_GROUPS - 1 ? RM_GROUP_NORMAL : value + 1;
        more_to(where, MORE_GROUP, to);
        say_lock("ochre click: LFO group (0 normal, 1 dotted, 2 triplet)", to);
    }
    if (click_new(CLICK_RANGE) && more_change(where, MORE_RANGE, &value)) {      // v0.14: +LO, LO, HI, round
        int to = RANGE_ORDER[(place_in(RANGE_ORDER, RM_RANGES, value) + 1) % RM_RANGES];
        more_to(where, MORE_RANGE, to);
        say_lock("grey click: RANGE (0 LO, 1 HI, 2 +LO, 3 NOTE)", to);
    }
    if (click_new(CLICK_SOURCE) && more_change(where, MORE_SOURCE, &value)) {
        int to = SOURCE_NEXT[clamp_int(value, 0, RM_SOURCES - 1)];
        more_to(where, MORE_SOURCE, to);
        say_lock("shift + red click: SOURCE (0 normal, 1 input as carrier, 2 input x wave, 3 input + signal x wave, "
                 "4 signal as carrier)", to);
    }
    int delta = div_turned - div_used;
    int detents = delta / STEP;                           // STEP is a power of two: a shift, not a division
    if (detents != 0) {
        div_used += detents * STEP;
        if (locked && more_change(where, MORE_DIV, &value)) more_to(where, MORE_DIV, clamp_int(value + detents, 0, RM_DIVS - 1));
    }
    delta = ratio_turned - ratio_used;                    // v0.15: RANGE NOTE's ratio, a detent a step
    detents = delta / STEP;
    if (detents != 0) {
        ratio_used += detents * STEP;
        if (fm[MORE_RANGE] == RM_RANGE_NOTE && more_change(where, MORE_RATIO, &value))
            more_to(where, MORE_RATIO, clamp_int(value + detents, 0, RM_RATIOS - 1));
    }
}

// The counts since the last frame, applied to the place whose page is up. v0.14: shift + blue turns the LFO's wave
// (sine, triangle, square, as v0.12's shift + blue), shift + grey RANGE in the order +LO, LO, HI; ochre OFFSET and red
// DRIVE as before.
static void apply_controls(u32 where, u32 ms) {
    apply_freq(where, ms);
    static const int SHIFT_MORE[KNOBS] = { MORE_WAVE, MORE_OFFSET, MORE_CWAVE, MORE_DRIVE };   // v0.14b: grey the carrier's wave
    for (u32 i = 0; i < (u32)KNOBS; ++i) {
        int delta = turned[i] - used[i];
        int steps = delta / STEP;                         // STEP is a power of two: a shift, not a division
        if (steps == 0) continue;
        used[i] += steps * STEP;
        int more = SHIFT_MORE[i], value = 0;
        if (!more_change(where, more, &value)) continue;
        if (more == MORE_CWAVE) value = steps > 0 ? RM_CWAVE_TRI : RM_CWAVE_SINE;   // v0.14b: clockwise triangle, back sine
        else if (more == MORE_WAVE) value = LFO_WAVE_ORDER[clamp_int(place_in(LFO_WAVE_ORDER, 3, value) + steps, 0, 2)];
        else value = clamp_int(value + steps, 0, MORE_HIGH[more]);
        more_to(where, more, value);
        if (more == MORE_WAVE) say_lock("shift + blue turn: LFO wave (0 sine, 1 square, 2 triangle)", value);
        if (more == MORE_CWAVE) say_lock("shift + grey turn: carrier wave (0 sine, 1 triangle)", value);
    }
    apply_lock(where);
}

// ---------------------------------------------------------------- the page (T3)

static const unsigned BLUE = OP1F_COLOUR(0x3c, 0x60, 0x87), OCHRE = OP1F_COLOUR(0x8a, 0x65, 0x3c);
static const unsigned GREY = OP1F_COLOUR(0xa2, 0xa4, 0xa6), RED = OP1F_COLOUR(0xe5, 0x28, 0x17);
static const unsigned WHITE = OP1F_COLOUR(0xcd, 0xd0, 0xc2), BLACK = OP1F_COLOUR(0, 0, 0);
static const unsigned DARK = OP1F_COLOUR(0x30, 0x30, 0x30);
static const unsigned SIGN_DIM = OP1F_COLOUR(0x3a, 0x3c, 0x3e);   // v0.14c: the quaver and phase sign while PHASE RST is FREE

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

static void add_text(char* out, const char* more) {
    u32 at = 0; while (out[at]) ++at;
    while (*more) out[at++] = *more++;
    out[at] = 0;
}

static void hertz_number(char* out, u32 tenths);

// Tenths of a hertz as text: "0.6Hz", "12.3Hz", "440Hz", "3.9kHz" (v0.11 BETA: with the unit, Krikor).
static void hertz_text(char* out, u32 tenths) {
    hertz_number(out, tenths);
    add_text(out, tenths >= 10000 ? "kHz" : "Hz");
}

// v0.11: a locked division: "1/1" (a bar) .. "1/64", then "." dotted or "T" triplet (as the Gristleizer's page).
static void division_text(char* out, int div, int group) {
    static const char* const DEN[RM_DIVS] = { "1", "2", "4", "8", "16", "32", "64" };
    const char* d = DEN[clamp_int(div, 0, RM_DIVS - 1)];
    u32 at = 0;
    out[at++] = '1'; out[at++] = '/';
    while (*d) out[at++] = *d++;
    if (group == RM_GROUP_DOTTED) out[at++] = '.'; else if (group == RM_GROUP_TRIPLET) out[at++] = 'T';
    out[at] = 0;
}

// v0.11: DRIVE as the drive stage's own gain, "0.0dB" .. "30.7dB" (no '+': the gain is never below 0 dB).
static void db_text(char* out, int drive) {
    u32 t = RM_DRIVE_DB10[clamp_int(drive, 0, 100)], whole = 0;
    while (t >= 10) { t -= 10; ++whole; }
    number_text(out, whole);
    u32 at = 0; while (out[at]) ++at;
    out[at++] = '.'; out[at++] = (char)('0' + t); out[at++] = 'd'; out[at++] = 'B'; out[at] = 0;
}

// Tenths of a hertz as a number: "0.6", "12.3", "440", "3.9" (kHz from 1 kHz).
static void hertz_number(char* out, u32 tenths) {
    if (tenths >= 10000) {                               // 1 kHz and up: "3.9"
        u32 hundreds = 0;
        while (tenths >= 1000) { tenths -= 1000; ++hundreds; }  // hundreds of hertz
        u32 k = 0;
        while (hundreds >= 10) { hundreds -= 10; ++k; }
        number_text(out, k);
        u32 at = 0; while (out[at]) ++at;
        out[at++] = '.'; out[at++] = (char)('0' + hundreds); out[at] = 0;
        return;
    }
    if (tenths >= 1000) {                                // 100 Hz and up: whole hertz
        u32 whole = 0;
        while (tenths >= 10) { tenths -= 10; ++whole; }
        number_text(out, whole);
        return;
    }
    u32 whole = 0;
    while (tenths >= 10) { tenths -= 10; ++whole; }
    number_text(out, whole);
    u32 at = 0; while (out[at]) ++at;
    out[at++] = '.'; out[at++] = (char)('0' + tenths); out[at] = 0;
}

static const RmGlyph* glyph_of(char c) {
    for (u32 i = 0; RMP_GLYPH_CHARS[i]; ++i) if (RMP_GLYPH_CHARS[i] == c) return &RMP_GLYPH[i];
    return 0;
}

// v0.9: while switched off the whole page is dimmed (Krikor): every colour scaled by page_dim / 256.
static int page_dim = 256;
static unsigned C(unsigned c) {
    if (page_dim >= 256) return c;
    int r = (int)(c >> 11), g = (int)((c >> 5) & 63u), b = (int)(c & 31u);
    r = (r * page_dim) >> 8; g = (g * page_dim) >> 8; b = (b * page_dim) >> 8;
    return ((unsigned)r << 11) | ((unsigned)g << 5) | (unsigned)b;
}

// The big numerals; `right` not 0: x is the right edge.
static void paint_number(void* canvas, int x, int y, const char* text, unsigned colour, int right) {
    if (right) {
        int w = 0;
        for (u32 i = 0; text[i]; ++i) { const RmGlyph* g = glyph_of(text[i]); if (g) w += g->adv; }
        x -= w;
    }
    for (u32 i = 0; text[i]; ++i) {
        const RmGlyph* g = glyph_of(text[i]);
        if (!g) continue;
        if (g->w) op1f_paint_mask(canvas, x + g->dx, y + g->dy, g->w, g->h, g->cover, g->w, C(colour));
        x += g->adv;
    }
}

static int paint_word(void* canvas, int x, int y, int word, unsigned colour, int right) {
    const RmWord* w = &RMP_WORD[word];
    if (right) x -= w->w;
    op1f_paint_mask(canvas, x, y + w->dy, w->w, w->h, w->cover, w->w, C(colour));
    return w->w;
}

// One corner of the page: a label in its knob's colour over a value in the colour the eye gives it (v0.4).
static void paint_slot(void* canvas, int right, int top, int label, unsigned colour, const char* value, unsigned value_colour) {
    int x = right ? RMP_RIGHT_X : RMP_LEFT_X;
    paint_word(canvas, x, top ? RMP_TOP_LABEL_Y : RMP_LOW_LABEL_Y, label, colour, right);
    paint_number(canvas, x, top ? RMP_TOP_VALUE_Y : RMP_LOW_VALUE_Y, value, value_colour, right);
}

// Between two RGB565 colours: w 0 (a) .. 256 (b), with shifts only.
static unsigned blend(unsigned a, unsigned b, int w) {
    int ar = (int)(a >> 11), ag = (int)((a >> 5) & 63u), ab = (int)(a & 31u);
    int br = (int)(b >> 11), bg = (int)((b >> 5) & 63u), bb = (int)(b & 31u);
    ar += ((br - ar) * w) >> 8; ag += ((bg - ag) * w) >> 8; ab += ((bb - ab) * w) >> 8;
    return ((unsigned)ar << 11) | ((unsigned)ag << 5) | (unsigned)ab;
}

// MIX's bar, bottom right (v0.15, Krikor, as the Gristleizer v0.1.7: horizontal, so the bottom row lines up with the
// top row): 12 upright lines in the value's rows, ending at the right edge, `lit` of them in `lit_colour` from the
// left, the rest dark; its label in the knob's colour. 0..100 in.
static void paint_bar(void* canvas, int label, unsigned colour, int value, unsigned lit_colour) {
    paint_word(canvas, RMP_RIGHT_X, RMP_LOW_LABEL_Y, label, colour, 1);
    int lit = (clamp_int(value, 0, 100) * RMP_BAR_LINES * 656 + 32768) >> 16;   // x / 100 as x * 656 >> 16
    const int x0 = RMP_RIGHT_X - (RMP_BAR_LINES - 1) * RMP_BAR_PITCH - RMP_BAR_W;
    for (int i = 0; i < RMP_BAR_LINES; ++i)
        op1f_paint_box(canvas, x0 + i * RMP_BAR_PITCH, RMP_LOW_VALUE_Y + RMP_NUM_DY, RMP_BAR_W, RMP_NUM_H, C(i < lit ? lit_colour : DARK));
}

// ---- the eye and the lightning (gen_eye.py's and gen_bolt.py's shapes in ringmod_page.h, vector art with soft edges at
// the screen's resolution; red, purple and dark blue only). v0.9 (Krikor): how wide the lids open: MIX, and wide open
// towards the top of FREQ, where the inside turns to blood (from 300 Hz to 4 kHz). While switched off: the eye open as
// MIX sets it, still, and the whole page dimmed to half, as the unit's own effect pages; the pupil (a cat's: a dark lens
// with pointed ends and a violet rim) breathes with the LFO: a thin slit at its bottom, a wide lens at its top; the red
// centre disc's size is AMOUNT: a dot at 0, filling the ring at 100; the lightning follows the sound coming in (the drive
// stage's peak of each block): power = DRIVE x that level (0..300). A rise of the level starts a strike (at most one
// every STRIKE_GAP frames); while the level holds, the bolts grow out to the reach it gives and flicker; as it falls they
// draw back, and they fade out when it is gone.
// v0.13 (Krikor 2026-12-20, "think of the eye of Sauron": a watching eye): the iris follows the audio. It looks left
// and right with the stereo balance (each side's drive-stage peak, compared in eighths of an octave: 12 dB one side
// louder is all the way), up with the level (silence in the middle, the LEVEL lamp's red at the top), eased in over
// about 8 frames; on a hit (the level rising by half again, above the lamp's green) it darts (a jump of up to 14 pixels
// that dies away in a few frames) and the lids blink once (at most every 12 frames). In silence it drifts slowly about
// the middle. The carrier's own blinks (v0.7-v0.12) are gone: the hits blink now.
enum { STRIKE_IDLE = 0, STRIKE_LIVE = 1 };
enum { STRIKE_GAP = 4, OPEN_TOP = RME_STAGES - 1, DIM_OFF = 128 };   // v0.9: half, as the unit's own punch page (Krikor's photos)
enum { LOOK_X = 38, LOOK_UP = 9, LOOK_DOWN = 3, BLINK_GAP = 12, QUIET = 3146 };   // v0.13: the gaze's reach, in pixels
static_assert(RMB_BOLTS <= 32 && RMB_BOLTS > 3 && RMB_BOLTS % 3 != 0, "a strike's bolts are taken 3 apart: all are met");
static struct {
    int open, step;                         // how far the lids open between blinks (0 .. OPEN_TOP), frames since it moved
    int stage;                              // how open they are in this frame (0 .. OPEN_TOP)
    u32 tick, rng;
    u32 blink, ms;                          // the blink's phase (2^32 a blink), and the frame's time it was moved to
    int phase, gap, grown, reach;           // the strike: live or not, frames since it began, chunks out, most painted
    u32 bolts;                              // the strike's bolts, a bit each
    int at;                                 // the next bolt to add
    int bright;                             // 0 .. 256
    int env;                                // the input's level: up at once, down by half a frame (volts Q16)
    int heat;                               // 0 .. 256: how high the carrier is
    int gx, gy;                             // v0.13: where the iris looks, pixels x 256 from the middle (up negative)
    int jx, jy;                             // v0.13: the dart's jump, pixels x 256, dying away
    int lev;                                // v0.13: the level the gaze follows: up in 4 frames, down in 16 (volts Q16)
    int blinking, blink_gap;                // v0.13: a hit's blink under way; frames since the last began
} eye = { 0, 0, 0, 0, 0x2b5e11a7u, 0, 0, STRIKE_IDLE, 0, 0, RMB_LONGEST, 0u, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1000 };

static u32 ms_now;                                  // the frame's time (ms), for the blink

static u32 eye_random() { eye.rng = eye.rng * 1664525u + 1013904223u; return eye.rng >> 16; }

// How high the carrier is, 0 .. 256, straight in hertz from 300 Hz to 4 kHz: x / 37,000 as x * 453 >> 16.
static int carrier_heat(u32 hz10) {
    if (hz10 <= 3000u) return 0;
    if (hz10 >= 40000u) return 256;
    return (int)(((hz10 - 3000u) * 453u) >> 16);
}

// v0.13: log2 of a level in eighths of an octave (0 for 0): the top bit's place, then the next three bits.
static int log8(u32 x) {
    if (x == 0u) return 0;
    int n = 0;
    while (x >= 16u) { x >>= 1; ++n; }               // x now 8..15 (or under 8 for small values)
    while (x < 8u) { x <<= 1; --n; }
    return 8 * n + (int)(x - 8u);
}

// A slow triangle, -256 .. 256, of `period` frames (a power of two), for the drift in silence.
static int slow_wave(u32 tick, int shift) {
    int t = (int)((tick << (16 - shift)) & 0xffffu) - 32768;   // -32768 .. 32767 over the period
    t = t < 0 ? -t : t;                                          // 0 .. 32768
    return (t >> 6) - 256;
}

// The strike's size from DRIVE x level (power 0 .. 300): x / 300 as x * 218 >> 16.
static int strike_count(int power) { return power <= 0 ? 0 : (power * (int)RMB_BOLTS * 218 + 65535) >> 16; }
static int strike_reach(int power) { return power <= 0 ? 0 : 3 + ((power * ((int)RMB_LONGEST - 3) * 218 + 32768) >> 16); }

// One frame of the eye: `hit` the drive stage's peak since the last frame (volts Q16), `left` and `right` each side's
// (v0.13), `drive` 0..100.
static void eye_step(int on, int mix, u32 hz10, u32 ms, int drive, int hit, int left, int right) {
    ++eye.tick;
    eye.heat = carrier_heat(hz10);
    // how far the lids open between blinks: 3..7 by MIX, wider towards the top of FREQ; a stage every 2 frames
    int base = 3 + ((clamp_int(mix, 0, 100) * 4 * 656 + 32768) >> 16);     // mix / 100 as x * 656 >> 16
    int target = base + (((OPEN_TOP - base) * eye.heat + 128) >> 8);
    if (++eye.step >= 2) {
        eye.step = 0;
        if (eye.open < target) ++eye.open; else if (eye.open > target) --eye.open;
    }

    // the lightning's level, and the hit
    int prev = eye.env;
    int down = eye.env >> 1;                                         // half a frame: gone in a few frames
    eye.env = hit > down ? hit : down;
    if (eye.env < QUIET) eye.env = 0;                                // under half the lamp's green: nothing
    int onset = on && hit > 6291 && hit > prev + (prev >> 1);        // above the lamp's green, and rising

    // v0.13: the gaze. Its level: up in about 4 frames, down in about 16.
    int lv = hit;
    eye.lev += lv > eye.lev ? (lv - eye.lev) >> 2 : -((eye.lev - lv) >> 4);
    int tx = 0, ty = 0;
    if (on && eye.lev >= QUIET) {
        int bal = log8((u32)right) - log8((u32)left);                // + : the right louder; 16 eighths = 12 dB
        tx = (clamp_int(bal, -16, 16) * LOOK_X * 256) >> 4;
        int up = log8((u32)eye.lev) - log8((u32)QUIET);              // 0 .. about 43 at the lamp's red
        ty = -((clamp_int(up, 0, 43) * LOOK_UP * 256 * 381) >> 14);  // x / 43 as x * 381 >> 14
    } else if (on) {                                                 // silence: a slow drift about the middle
        tx = slow_wave(eye.tick, 9) * 10;                            // 512 frames (8.5 s) side to side, 10 pixels
        ty = (slow_wave(eye.tick + 77u, 8) * LOOK_DOWN);             // 256 frames up and down, 3 pixels
    }
    eye.gx += (tx - eye.gx) >> 3;
    eye.gy += (ty - eye.gy) >> 3;
    if (onset) {                                                     // a hit: a dart, and a blink
        eye.jx = ((int)(eye_random() >> 5) - 1024) * 7 >> 1;         // -14 .. 14 pixels (x 256)
        eye.jy = ((int)(eye_random() >> 8) - 128) * 5 >> 1;          // -5 .. 5
        if (eye.blink_gap >= BLINK_GAP && !eye.blinking) { eye.blinking = 1; eye.blink = 40u << 26; eye.blink_gap = 0; }
    }
    eye.jx -= eye.jx >> 2; eye.jy -= eye.jy >> 2;                    // the dart dies away
    if (eye.blink_gap < 1000) ++eye.blink_gap;

    // the blink: a hit's runs once through the shape, at 3 shapes a second (shut and open again in 125 ms)
    u32 dt = eye.tick == 1u ? 0u : ms - eye.ms;
    eye.ms = ms;
    if (dt > 50u) dt = 50u;
    if (eye.blinking) {
        u32 before = eye.blink;
        eye.blink += 30u * dt * 429497u;                             // 2^32 / 10,000: tenths a second x ms
        if (eye.blink < before) { eye.blinking = 0; eye.blink = 0; } // round once: open again
    }
    eye.stage = (eye.open * (int)RME_BLINK_SHAPE[eye.blink >> 26] + 128) >> 8;

    // the lightning, from the sound coming in
    int e = eye.env < 132383 ? eye.env : 132383;                    // the LEVEL lamp's red
    int power = on ? (((e >> 8) * clamp_int(drive, 0, 100) * 380) >> 16) : 0;   // 0..300: 517 x 100 x 380 >> 16
    if (eye.gap < 1000) ++eye.gap;
    if (power > 0 && eye.open >= 3 && (eye.phase == STRIKE_IDLE || (onset && eye.gap >= STRIKE_GAP))) {
        eye.phase = STRIKE_LIVE; eye.gap = 0; eye.grown = 0; eye.bolts = 0u;
        eye.at = (int)((eye_random() * (u32)RMB_BOLTS) >> 16);
    }
    if (eye.phase == STRIKE_IDLE) return;
    int have = 0;
    for (int b = 0; b < (int)RMB_BOLTS; ++b) have += (int)((eye.bolts >> b) & 1u);
    int want = strike_count(power);
    for (int i = 0; i < (int)RMB_BOLTS && have < want; ++i) {        // more bolts as the level rises
        if (!(eye.bolts & (1u << eye.at))) { eye.bolts |= 1u << eye.at; ++have; }
        eye.at += 3; if (eye.at >= (int)RMB_BOLTS) eye.at -= (int)RMB_BOLTS;
    }
    int reach = strike_reach(power);
    if (eye.grown < reach) { eye.grown += 2; if (eye.grown > reach) eye.grown = reach; }
    else if (eye.grown > reach) { eye.grown -= 2; if (eye.grown < reach) eye.grown = reach; }
    if (power > 0) {
        if (eye.bright < 192 || (eye.tick & 3u) == 0u) eye.bright = 192 + (int)(eye_random() >> 10);   // a flicker
    } else {
        eye.bright -= 32;
    }
    if (eye.bright <= 0 || (power <= 0 && eye.grown <= 0)) { eye.phase = STRIKE_IDLE; eye.bright = 0; eye.bolts = 0u; eye.grown = 0; }
}

// v0.13: where the iris is drawn this frame, pixels from its middle place (the gaze and the dart), held inside the eye.
static int look_x() { return clamp_int((eye.gx + eye.jx) >> 8, -LOOK_X - 6, LOOK_X + 6); }
static int look_y() { return clamp_int((eye.gy + eye.jy) >> 8, -LOOK_UP - 4, LOOK_DOWN + 4); }

// A shape (runs a row) laid over the screen in `colour`, moved by (dx, dy): one op1f_paint_mask a run.
static void paint_runs(void* canvas, const RmShape* sh, const unsigned char* runs, int dx, int dy, unsigned colour) {
    const unsigned char* p = runs + sh->at;
    for (int r = 0; r < sh->h; ++r) {
        int n = *p++;
        for (int i = 0; i < n; ++i) {
            int x = p[0], len = p[1];
            p += 2;
            op1f_paint_mask(canvas, sh->x + x + dx, sh->y + r + dy, len, 1, p, len, colour);
            p += len;
        }
    }
}

// The same, for a shape of the iris (its coordinates in the iris's picture), cut to the eye's inside in this frame.
static void paint_iris_shape(void* canvas, int which, const unsigned char* span, unsigned colour, int ox, int oy) {
    const RmShape* sh = &RME_SHAPE[which];
    const unsigned char* p = RME_RUNS + sh->at;
    for (int r = 0; r < sh->h; ++r) {
        int y = RME_ICY + oy + sh->y + r;                // the row in the eye's box (v0.13: moved by the gaze)
        int a = 0, b = 0;
        if (y >= 0 && y < RME_H) { a = span[2 * y]; b = span[2 * y + 1]; }
        int n = *p++;
        for (int i = 0; i < n; ++i) {
            int x = RME_ICX + ox + sh->x + p[0], len = p[1];
            const unsigned char* cover = p + 2;
            p += 2 + len;
            int from = x > a ? x : a, to = x + len < b ? x + len : b;
            if (from < to) op1f_paint_mask(canvas, RME_X + from, RME_Y + y, to - from, 1, cover + (from - x), to - from, colour);
        }
    }
}

// The strike's bolts, their grown chunks: each chunk's white halo, then its red core, a band (up to 8 rows) a call.
// Painted before the eye and the values, which lie over them.
static void bolts_paint(void* canvas) {
    if (eye.phase == STRIKE_IDLE || eye.bright <= 0) return;
    unsigned halo = blend(BLACK, RME_PAL[RME_WHITE], eye.bright), core = blend(BLACK, RME_PAL[RME_DISC], eye.bright);
    int grown = eye.grown < eye.reach ? eye.grown : eye.reach;
    for (int b = 0; b < (int)RMB_BOLTS; ++b) {
        if (!(eye.bolts & (1u << b))) continue;
        int first = RMB_BOLT[b].first, count = RMB_BOLT[b].count;
        for (int c = first; c < first + count && RMB_ORDER[c] < grown; ++c) {
            int core_at = RMB_CHUNK_CORE[c], end = RMB_CHUNK_AT[c + 1];
            for (int i = RMB_CHUNK_AT[c]; i < end; ++i) {           // the halo's bands, then the core's
                const RmBand* band = &RMB_BAND[i];
                op1f_paint_mask(canvas, band->x, band->y, band->w, band->h, RMB_MASK + band->at, band->w, i < core_at ? halo : core);
            }
        }
    }
}

// The eye, back to front: the inside (flat, row by row; blood towards the top of FREQ), the iris (ring and band; a
// picture, painted only where the ring is, or while dimmed two masks) cut to the inside, the red disc (AMOUNT) and the
// pupil (the LFO) cut to it too, then the lid line.
// v0.13 (Krikor 2026-12-20): the inside's colour is the carrier's frequency as it plays (the LFO's sweep
// included): near black at 0.05 Hz, purple in the middle, red at 4 kHz, on a log scale. Below 6 Hz it undulates:
// bands of its inverse (a solarisation) run down the eye in step with the carrier's own phase, stronger as it slows
// (all of it from 1 Hz down). A colour a row: no more painting than v0.12's flat inside.
static const unsigned EYE_BLACK = OP1F_COLOUR(0x17, 0x14, 0x1b), EYE_PURPLE = OP1F_COLOUR(0x5a, 0x0c, 0x7a);
static const unsigned EYE_RED = OP1F_COLOUR(0xa8, 0x00, 0x14);
static unsigned invert565(unsigned c) { return (~c) & 0xffffu; }
static unsigned eye_colour(int t) {                    // t 0 .. 256: black, purple, red
    return t < 128 ? blend(EYE_BLACK, EYE_PURPLE, t << 1) : blend(EYE_PURPLE, EYE_RED, (t - 128) << 1);
}
static int eye_t, eye_sol;                             // this frame: the colour's place (0..256), the solarisation (0..256)
static u32 eye_phase;                                  // the carrier's phase at the last block

static void eye_paint(void* canvas, int disc, int slit) {
    const unsigned char* span = RME_SPAN + eye.stage * (RME_H * 2);
    unsigned base = eye_colour(eye_t), inside = C(base), sol = invert565(base);
    int picture = page_dim >= 256;
    int ox = look_x(), oy = look_y(), icx = RME_ICX + ox, icy = RME_ICY + oy;   // v0.13: the gaze
    for (int y = 0; y < RME_H; ++y) {
        int a = span[2 * y], b = span[2 * y + 1];
        if (a >= b) continue;
        unsigned row = inside;
        if (eye_sol > 0) {                             // a band: the phase's triangle over 1.5 cycles down the eye
            int w = (int)(((eye_phase >> 16) + (u32)y * 1638u) & 0xffffu) - 32768;   // 65536 x 1.5 / 60 a row
            w = w < 0 ? -w : w;                        // 0 .. 32768
            int band = w > 16384 ? (w - 16384) >> 6 : 0;   // the top half of the triangle only: hard-edged bands, 0..256
            row = C(blend(base, sol, (band * eye_sol) >> 9));   // up to half way to the inverse
        }
        op1f_paint_box(canvas, RME_X + a, RME_Y + y, b - a, 1, row);
    }
    // the iris over it, a row a call, cut to the iris's own span and to the inside (v0.14: as v0.12, with no key: the
    // picture's pixels inside its span are all the iris's, none the key's, so the picture is the same as v0.13's keyed
    // rows; the unit's log had v0.13's frame call ~2.5 ms dearer)
    for (int y = 0; picture && y < RME_H; ++y) {
        int iy = y - icy;
        if (iy < 0 || iy >= RME_IH) continue;
        int a = span[2 * y], b = span[2 * y + 1];
        if (a >= b) continue;
        int l = icx + RME_IRIS_SPAN[2 * iy], r = icx + RME_IRIS_SPAN[2 * iy + 1];
        int from = l > a ? l : a, to = r < b ? r : b;
        if (from < to) op1f_paint_block(canvas, RME_X + from, RME_Y + y, to - from, 1, RME_IRIS + iy * RME_IW + (from - icx), RME_IW, -1);
    }
    if (eye.stage > 0) {
        if (!picture) {
            paint_iris_shape(canvas, RMS_BAND, span, C(RME_PAL[RME_BAND]), ox, oy);
            paint_iris_shape(canvas, RMS_RING, span, C(RME_PAL[RME_RING]), ox, oy);
        }
        paint_iris_shape(canvas, RMS_DISC + disc, span, C(RME_PAL[RME_DISC]), ox, oy);
        paint_iris_shape(canvas, RMS_RIM + slit, span, C(RME_PAL[RME_SLIT]), ox, oy);     // the cat's pupil, its violet rim
        paint_iris_shape(canvas, RMS_SLIT + slit, span, C(RME_PAL[RME_PUPIL]), ox, oy);   // and its dark lens over it
    }
    paint_runs(canvas, &RME_SHAPE[RMS_LID + eye.stage], RME_RUNS, RME_X, RME_Y, C(RME_PAL[RME_LID]));
}

// The live input's kind as OS 1.7.3 keeps it (display thread only).
static int input_icon() {
    u32 kind = RM_INPUT_KIND;
    if (kind == 0u) return RM_HEADSET ? (int)RMI_HEADSET : (int)RMI_MIC;
    if (kind == 1u) return (int)RMI_LINE;
    return (int)RMI_CLOSED;                                        // v0.10: radio, USB, resampling are not used
}

// v0.13: a small wave picture (sine, triangle, square) beside a label.
static void paint_small_wave(void* canvas, int x, int y, int kind, unsigned colour) {
    const unsigned char* pic = kind == 2 ? RMP_SW_SQR : kind == 1 ? RMP_SW_TRI : RMP_SW_SINE;
    op1f_paint_mask(canvas, x, y, RMP_SW_W, RMP_SW_H, pic, RMP_SW_W, C(colour));
}
static int lfo_wave_kind(int wave) { return wave == RM_WAVE_TRI ? 1 : wave == RM_WAVE_SQUARE ? 2 : 0; }   // 0 sine 1 tri 2 square
static int carrier_wave_kind(int cwave) { return cwave == RM_CWAVE_TRI ? 1 : 0; }




static void paint(void* canvas, u32 where, u32 how, u32 shift) {
    int k[KNOBS];                                         // filled one by one: an array's initialiser may become a memcpy
    k[KNOB_RATE] = 500; k[KNOB_AMOUNT] = 0; k[KNOB_FREQ] = 4000; k[KNOB_MIX] = 100;
    const int* m = fm;                                    // v0.14: the frame's more values (read once in the frame)
    int have[KNOBS];
    for (u32 i = 0; i < (u32)KNOBS; ++i) have[i] = op1f_param_heard(&op1f_card_ringmod, ASK, where, i, &k[i]) == 0;
    RmValues v = { k[KNOB_FREQ], k[KNOB_MIX], k[KNOB_RATE], k[KNOB_AMOUNT], m[MORE_DRIVE], m[MORE_RANGE], m[MORE_WAVE], m[MORE_OFFSET],
                   m[MORE_CWAVE], m[MORE_SOURCE] };
    char text[12];
    int off = (how & (u32)OP1F_SHOWN_OFF) != 0u;
    page_dim = off ? (int)DIM_OFF : 256;                  // v0.9: dimmed while switched off

    // the base's blank page writes the effect's name at the top centre, rows 12 to 32 (module/build_r6d_cards.cpp,
    // paint_name: NAME_Y 12, scale 3, centred on its measured width). v0.13: only the name's box is covered, measured
    // as the base measures it (a canvas of 0 paints nothing), 2 pixels round it: about 4,000 pixels a frame in place of
    // v0.12's 17,280 (rows 0 to 35 across the screen), so that the page costs no more than v0.12's with the eye moving
    int name_w = op1f_paint_text(0, 0, 0, "the ring", BLACK, 3);
    if (name_w > 0 && name_w < 470) op1f_paint_box(canvas, ((480 - name_w) >> 1) - 2, 10, name_w + 4, 26, BLACK);
    else op1f_paint_box(canvas, 0, 0, 480, 36, BLACK);    // not measured: as v0.12

    // the lightning, then the eye over it
    int lfo = where < (u32)PLACES ? lamp_lfo[where] : 0;
    int source = where < (u32)PLACES ? heard[where] : HEARD_INT;
    int hit = 0, side_l = 0, side_r = 0;
    if (where < (u32)PLACES) {                            // the peaks since the last frame
        hit = lamp_hit[where]; lamp_hit[where] = 0;
        side_l = lamp_side[where][0]; side_r = lamp_side[where][1]; lamp_side[where][0] = 0; lamp_side[where][1] = 0;
    }
    u32 hz10 = rm_carrier_tenths(&v);
    u32 hz_play = hz10;                                   // v0.13: the carrier as it plays (the LFO's sweep)
    {                                                     // v0.13: the eye's colour from the carrier as it plays
        u32 inc = where < (u32)PLACES && lamp_seen[where] ? (u32)lamp_cinc[where] : 0u;
        if (inc == 0u) inc = (u32)RM_INC_LO;
        else hz_play = rm_tenths(inc);
        int t = log8(inc) - log8((u32)RM_INC_SLOW);       // 0 at 0.05 Hz .. 130 at 4 kHz (eighths of an octave)
        eye_t = clamp_int((t * 504) >> 8, 0, 256);
        int s6 = log8(584421u) - log8(inc);              // 6 Hz's step is 584,421: above it none
        eye_sol = clamp_int(s6 * 12, 0, 256);            // all of it 2.6 octaves lower (about 1 Hz)
        eye_phase = where < (u32)PLACES ? (u32)lamp_cphase[where] : 0u;
    }
    eye_step(!off, k[KNOB_MIX], hz_play, ms_now, m[MORE_DRIVE], hit, side_l, side_r);
    int lfo_up = clamp_int(lfo, -32767, 32767) + 32768;                       // 1 .. 65535
    int slit = (lfo_up * RME_SLITS) >> 16;                                    // narrow at the LFO's bottom, wide at its top
    int disc = (clamp_int(k[KNOB_AMOUNT], 0, 100) * (RME_DISCS - 1) * 656 + 32768) >> 16;
    bolts_paint(canvas);
    eye_paint(canvas, disc, slit);

    // the values' colours match the eye (v0.7)
    static const unsigned char OPEN_COLOUR[RME_STAGES] = { RME_DARK_RED, RME_DARK_RED, RME_DARK_RED, RME_DARK_RED,
                                                           RME_MID_RED, RME_MID_RED, RME_LID, RME_DISC };
    unsigned rate_colour = blend(RME_PAL[RME_SLIT], RME_PAL[RME_WHITE_VIOLET], lfo_up >> 9);
    unsigned freq_colour = RME_PAL[RME_LID];
    unsigned amount_colour = RME_PAL[RME_DISC];
    unsigned mix_colour = RME_PAL[OPEN_COLOUR[eye.open]];
    unsigned drive_colour = RME_PAL[RME_DISC];
    unsigned icon_colour = RME_PAL[RME_RING];

    int lock = m[MORE_LOCK] != 0;
    int range = clamp_int(m[MORE_RANGE], 0, RM_RANGES - 1);
    {   // top right, with or without shift (v0.14b, Krikor): FREQ (grey); beside its label the carrier's wave (shift + grey
        // turn) and, small, RANGE (grey click)
        int noted = range == RM_RANGE_NOTE;               // v0.15: the note it follows and the ratio
        if (noted) {
            static const char* const RAT[RM_RATIOS] = { "/4", "/3", "/2", "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8" };
            static const char* const NAME[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            int n = last_note;
            u32 at = 0;
            if (n < 0) { text[at++] = '-'; }
            else {
                int o = 0; while (n >= 12) { n -= 12; ++o; }   // MIDI 60 = C4
                const char* nm = NAME[n]; while (*nm) text[at++] = *nm++;
                if (o == 0) { text[at++] = '-'; text[at++] = '1'; } else text[at++] = (char)('0' + o - 1);
            }
            text[at++] = ' ';
            const char* r = RAT[clamp_int(m[MORE_RATIO], 0, RM_RATIOS - 1)]; while (*r) text[at++] = *r++;
            text[at] = 0;
        } else if (have[KNOB_FREQ]) {
            u32 h100 = rm_hundredths(rm_carrier_inc(&v));     // v0.13: under 1 Hz (+LO) in hundredths, "0.05Hz"
            if (h100 < 100u) { text[0] = '0'; text[1] = '.'; u32 t = 0, r = h100; while (r >= 10u) { r -= 10u; ++t; }
                               text[2] = (char)('0' + t); text[3] = (char)('0' + r); text[4] = 0; add_text(text, "Hz"); }
            else hertz_text(text, hz10);
        } else text[0] = '-', text[1] = 0;
        int lw = paint_word(canvas, RMP_RIGHT_X, RMP_TOP_LABEL_Y, RMW_FREQ, GREY, 1);
        int wx = RMP_RIGHT_X - lw - 8 - RMP_SW_W;
        paint_small_wave(canvas, wx, RMP_TOP_LABEL_Y + 2, carrier_wave_kind(m[MORE_CWAVE]), WHITE);
        paint_word(canvas, wx - 6, RMP_TOP_LABEL_Y, range == RM_RANGE_SLOW ? RMW_PLUS_LO : range == RM_RANGE_HI ? RMW_HI
                   : noted ? RMW_NOTE : RMW_LO, WHITE, 1);
        paint_number(canvas, RMP_RIGHT_X, RMP_TOP_VALUE_Y, text, freq_colour, 1);
    }
    {   // top left, with or without shift (v0.14c, Krikor): LFO (blue; "RATE" left out), its wave beside the label (shift +
        // blue turns), then a quaver and a phase sign, lit while PHASE RST is MIDI NOTE (shift + blue click), dim while
        // FREE; under it the rate, or the division that plays while locked
        if (lock) {                                       // v0.11: the division that plays (a slower one past 25 Hz)
            int div = where < (u32)PLACES && lamp_seen[where] && lamp_div[where] >= 0 ? lamp_div[where] : m[MORE_DIV];
            division_text(text, div, m[MORE_GROUP]);
        } else if (have[KNOB_RATE]) hertz_text(text, rm_lfo_tenths(&v)); else text[0] = '-', text[1] = 0;
        paint_slot(canvas, 0, 1, RMW_LFO, BLUE, text, rate_colour);
        int x = RMP_LEFT_X + RMP_WORD[RMW_LFO].w + 8;
        paint_small_wave(canvas, x, RMP_TOP_LABEL_Y + 2, lfo_wave_kind(m[MORE_WAVE]), WHITE);
        unsigned sc = m[MORE_PHASE] == RM_PHASE_NOTES ? WHITE : SIGN_DIM;
        x += RMP_SW_W + 10;
        op1f_paint_mask(canvas, x, RMP_TOP_LABEL_Y - 1, RMP_SYM_NOTE_W, RMP_SYM_H, RMP_SYM_NOTE, RMP_SYM_NOTE_W, C(sc));
        x += RMP_SYM_NOTE_W + 3;
        op1f_paint_mask(canvas, x, RMP_TOP_LABEL_Y - 1, RMP_SYM_PHI_W, RMP_SYM_H, RMP_SYM_PHI, RMP_SYM_PHI_W, C(sc));
    }
    if (!shift) {
        if (have[KNOB_AMOUNT]) number_text(text, (u32)clamp_int(k[KNOB_AMOUNT], 0, 100)); else text[0] = '-', text[1] = 0;
        paint_slot(canvas, 0, 0, RMW_AMOUNT, OCHRE, text, amount_colour);
        paint_bar(canvas, RMW_MIX, RED, have[KNOB_MIX] ? k[KNOB_MIX] : 0, mix_colour);
    } else {
        // top left and top right: as without shift (v0.14c and v0.14b), painted above
        number_text(text, (u32)clamp_int(m[MORE_OFFSET], 0, RM_OFFSET_TOP));
        u32 at = 0; while (text[at]) ++at;
        text[at++] = '%'; text[at] = 0;
        paint_slot(canvas, 0, 0, RMW_OFFSET, OCHRE, text, WHITE);
        db_text(text, m[MORE_DRIVE]);                     // v0.11: in dB, the drive stage's gain
        paint_slot(canvas, 1, 0, RMW_DRIVE, RED, text, drive_colour);
    }

    // under the eye (v0.15b, Krikor 2026-12-20): the SOURCE as pictures (20 % smaller than the first preview's), the carrier first, then what it modulates,
    // joined by an arrow: INPUT AS CARRIER mic -> keys; INPUT x WAVE wave -> mic; INPUT + SIGNAL x WAVE wave -> mic +
    // keys; SIGNAL AS CARRIER keys -> mic; NORMAL nothing, with or without shift. Mic = the input's icon in its colour,
    // the red crossed socket while the input is not open (NORMAL then plays); keys, wave, arrow and plus white. Centred
    // under the eye; while switched off, dimmed with the page (page_dim). The sound is not touched.
    int src = clamp_int(m[MORE_SOURCE], 0, RM_SOURCES - 1);
    if (src != RM_SRC_NORMAL) {
        enum { P_MIC, P_KEYS, P_WAVE, P_ARROW, P_PLUS };
        static const unsigned char SEQ[RM_SOURCES][5] = {    // each mode's pictures, left to right; 0xff ends
            { 0xff, 0, 0, 0, 0 },
            { P_MIC, P_ARROW, P_KEYS, 0xff, 0 },
            { P_WAVE, P_ARROW, P_MIC, 0xff, 0 },
            { P_WAVE, P_ARROW, P_MIC, P_PLUS, P_KEYS },
            { P_KEYS, P_ARROW, P_MIC, 0xff, 0 } };
        int icon = source == HEARD_NO_INPUT ? (int)RMI_CLOSED : input_icon();   // not yet heard: the input the unit has
        int total = -RMP_SRC_GAP;
        for (int i = 0; i < 5 && SEQ[src][i] != 0xff; ++i) {
            int p = SEQ[src][i];
            total += (int)RMP_SRC_GAP + (p == P_MIC ? (int)RMP_ICON_SIZE : p == P_KEYS ? (int)RMP_SRC_KEYS_W : p == P_WAVE ? (int)RMP_SRC_WAVE_W
                                         : p == P_ARROW ? (int)RMP_SRC_ARROW_W : (int)RMP_SRC_PLUS_W);
        }
        int x = 240 - (total >> 1);
        const int mid = RMP_ICON_Y + (RMP_ICON_SIZE >> 1);       // the line's middle: the input icon's
        for (int i = 0; i < 5 && SEQ[src][i] != 0xff; ++i) {
            int p = SEQ[src][i];
            if (p == P_MIC) {
                op1f_paint_mask(canvas, x, RMP_ICON_Y, RMP_ICON_SIZE, RMP_ICON_SIZE, RMP_ICON[icon], RMP_ICON_SIZE,
                                C(icon == (int)RMI_CLOSED ? RED : icon_colour));
                x += RMP_ICON_SIZE;
            } else if (p == P_KEYS) {
                op1f_paint_mask(canvas, x, mid - (RMP_SRC_KEYS_H >> 1), RMP_SRC_KEYS_W, RMP_SRC_KEYS_H, RMP_SRC_KEYS,
                                RMP_SRC_KEYS_W, C(WHITE));
                x += RMP_SRC_KEYS_W;
            } else if (p == P_WAVE) {
                op1f_paint_mask(canvas, x, mid - (RMP_SRC_WAVE_H >> 1), RMP_SRC_WAVE_W, RMP_SRC_WAVE_H,
                                carrier_wave_kind(m[MORE_CWAVE]) ? RMP_SRC_WAVE_TRI : RMP_SRC_WAVE_SINE, RMP_SRC_WAVE_W, C(WHITE));
                x += RMP_SRC_WAVE_W;
            } else if (p == P_ARROW) {
                op1f_paint_mask(canvas, x, mid - (RMP_SRC_ARROW_H >> 1), RMP_SRC_ARROW_W, RMP_SRC_ARROW_H, RMP_SRC_ARROW,
                                RMP_SRC_ARROW_W, C(WHITE));
                x += RMP_SRC_ARROW_W;
            } else {
                op1f_paint_mask(canvas, x, mid - (RMP_SRC_PLUS_W >> 1), RMP_SRC_PLUS_W, RMP_SRC_PLUS_W, RMP_SRC_PLUS,
                                RMP_SRC_PLUS_W, C(WHITE));
                x += RMP_SRC_PLUS_W;
            }
            x += RMP_SRC_GAP;
        }
    }
    page_dim = 256;
}

static struct { u32 said, lines, strange_said, source_said; } page;

static void say_page(u32 how, u32 where) {
    u32 up = how & (u32)OP1F_SHOWN_UP, off = how & (u32)OP1F_SHOWN_OFF;
    u32 said = up ? (up | off | ((where & 127u) << 4)) : 0u;
    if (said == page.said) return;
    page.said = said;
    if (++page.lines > 16u) return;
    if (up) op1f_log(3, LOG_FILE, 1, "ringmod: its page is on the screen for place %u, switched %s", where, off ? "off" : "on");
    else op1f_log(3, LOG_FILE, 2, "ringmod: its page is no longer on the screen");
}

static void say_keys_and_input(u32 where) {
    u32 n = strange_count;
    if (n != page.strange_said) {
        page.strange_said = n;
        if (n <= 32u) op1f_log(3, LOG_FILE, 4, "ringmod: key %u went down on the page (not a key the page knows)", strange_key);
    }
    int h = where < (u32)PLACES ? heard[where] : HEARD_INT;
    int ep = where < (u32)PLACES ? ext_peak[where] : 0;
    // the source, the kind, the headset, and (v0.9) whether the input block holds sound (above -40 dBFS)
    u32 s = ((u32)h + 1u) | ((RM_INPUT_KIND & 255u) << 4) | ((u32)RM_HEADSET << 12) | ((ep > 327 ? 1u : 0u) << 20)
          | ((RM_INPUT_ROUTE & 255u) << 21);
    if (s != page.source_said) {
        page.source_said = s;
        if (++page.lines <= 32u)
            op1f_log(3, LOG_FILE, 5, "ringmod: carrier %s (input route word %u, input kind word %u, headset byte %u, "
                     "the input block's peak %d of 32767)",
                     h == HEARD_EXT ? "from the live input" :
                     h == HEARD_NO_INPUT ? "asked from the live input, which is not the mic or line in: the oscillator plays" : "from the oscillator",
                     (u32)RM_INPUT_ROUTE, (u32)RM_INPUT_KIND, (u32)RM_HEADSET, ep);
    }
}

static u32 started;

extern "C" void ringmod_frame(const Op1fFrame* now) OP1F_NAMED("ringmod_frame");
extern "C" void ringmod_frame(const Op1fFrame* now) {
    if (!started) {
        started = 1;
        op1f_log(3, LOG_FILE, 3, "ringmod: version 15b ready (The Ring v0.15b BETA by Krikor, %u bytes of state a place: "
                 "5 sources, carrier triangle / sine on shift + grey turns, RANGE +LO / LO / HI / NOTE on the grey click (NOTE: grey turns step the ratio), PHASE RST FREE / MIDI NOTE shown by the LFO's signs)",
                 (u32)sizeof(RmState));
    }
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    {                                                     // v0.15: the unit's mode changed: the notes held start again
        static u32 mode_seen = ~0u;                       // (the base may end notes without telling; the last note stays)
        if (now->mode != mode_seen) { mode_seen = now->mode; for (u32 i = 0; i < 4u; ++i) held[i] = 0u; held_changed = held_changed + 1u; }
    }
    u32 how = shown_how, where = shown_where;
    say_page(how, where);
    if (!(how & (u32)OP1F_SHOWN_UP)) {
        for (u32 i = 0; i < (u32)KNOBS; ++i) used[i] = turned[i];   // turns made elsewhere are not ours
        freq_used = freq_turned;
        div_used = div_turned;
        for (u32 c = 0; c < (u32)CLICKS; ++c) click_used[c] = clicked[c];
        lock_shown = 0;
        note_shown = 0;
        ratio_used = ratio_turned;
        return;
    }
    ms_now = now->ms;
    for (u32 i = 0; i < (u32)MORE_COUNT; ++i) {           // v0.14: the more values, once a frame (on failure: the start)
        fm[i] = MORE_START[i];
        op1f_more_heard(&op1f_card_ringmod, ASK, where, i, &fm[i]);
    }
    apply_controls(where, ms_now);
    lock_shown = fm[MORE_LOCK] != 0;                      // v0.11: blue turns and ochre clicks are ours while locked
    note_shown = fm[MORE_RANGE] == RM_RANGE_NOTE;         // v0.15: grey turns step RANGE NOTE's ratio
    check_latency(where, ms_now);
    say_keys_and_input(where);
    if (now->page == &op1f_card_ringmod && now->canvas != 0) paint(now->canvas, where, how, now->shift);
}
