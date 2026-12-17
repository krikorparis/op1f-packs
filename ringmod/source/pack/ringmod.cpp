// ringmod: an emulation of the Moog MF-102 ring modulator (PCB 11-330D) as an effect of the unit's own lists, through
// levels 8 and 10 of the base and base 65's more values (module/build_r6e_card.h). It changes no place of the firmware.
// The sound itself is ringmod_dsp.h; this file is the card's functions and the page (pictures: ringmod_page.h).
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
       KEY_CLICK_RATE = 54, KEY_CLICK_AMOUNT = 55, KEY_CLICK_FREQ = 56 };
enum { KNOB_RATE = 0, KNOB_AMOUNT = 1, KNOB_FREQ = 2, KNOB_MIX = 3 };
// The more values, in the order the recipe declares them: never moved, new ones only at the end (v0.11: the lock's).
enum { MORE_WAVE = 0, MORE_OFFSET = 1, MORE_RANGE = 2, MORE_DRIVE = 3, MORE_SOURCE = 4,
       MORE_LOCK = 5, MORE_DIV = 6, MORE_GROUP = 7, MORE_PHASE = 8, MORE_COUNT = 9 };
enum { SOURCE_INT = 0, SOURCE_EXT = 1, HEARD_INT = 0, HEARD_EXT = 1, HEARD_NO_INPUT = 2 };
static_assert(sizeof(RmState) <= 1024, "the state fits the working memory the recipe asks for");

extern "C" const Op1fCard op1f_card_ringmod OP1F_NAMED("op1f_card_ringmod");

// wave sine, offset 0, range HI, drive 30, INT; v0.11: free, 1/4, normal, PHASE RST FREE
static const int MORE_START[MORE_COUNT] = { 0, 0, 1, 30, SOURCE_INT, 0, RM_DIV_START, RM_GROUP_NORMAL, RM_PHASE_FREE };
static const int MORE_HIGH[MORE_COUNT] = { 1, RM_OFFSET_TOP, 1, 100, 1, 1, RM_DIVS - 1, RM_GROUPS - 1, RM_PHASES - 1 };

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

// v0.11: the notes begun on each instrument (the notes heard: any thread), for PHASE RST's NOTES.
static volatile u32 notes_begun[2];

extern "C" void ringmod_note(const Op1fNote* event) OP1F_NAMED("ringmod_note");
extern "C" void ringmod_note(const Op1fNote* event) {
    if (event->bytes < 24u || event->what != (u32)OP1F_NOTE_BEGINS || event->host > 1u) return;
    notes_begun[event->host] = notes_begun[event->host] + 1u;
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
    const int* ext = 0;
    int how = HEARD_INT;
    if (m[MORE_SOURCE] == SOURCE_EXT) {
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
static volatile u32 clicks;
static u32 clicks_used;
// v0.11: LFO RATE's turns while locked (divisions), and the clicks of the blue and ochre knobs; lock_shown is the
// shown place's lock as the frame function last read it (the input function takes blue turns and ochre clicks only
// while it is 1).
static volatile int div_turned;
static int div_used;
enum { CLICK_LOCK = 0, CLICK_PHASE = 1, CLICK_GROUP = 2, CLICKS = 3 };
static volatile int clicked[CLICKS];
static int click_used[CLICKS];
static volatile int lock_shown;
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
            freq_turned += event->turn;                   // FREQ: ours, with steps by the turn's speed (v0.8)
            return 1;
        }
        turned[event->key] += event->turn;
        return 1;                                         // shift + a knob on this page is ours
    }
    if (event->key == (u32)KEY_CLICK_FREQ) {
        if (event->what == (u32)OP1F_DOWN) { clicks = clicks + 1u; return 1; }
        return event->what == (u32)OP1F_UP;               // its up, after a down we took
    }
    // v0.11 (Krikor 2026-12-15): blue click: the lock; shift + blue click: PHASE RST; ochre click, only while locked:
    // the group. Unlocked, the ochre click stays the unit's.
    if (event->key == (u32)KEY_CLICK_RATE || event->key == (u32)KEY_CLICK_AMOUNT) {
        u32 bit = 1u << (event->key - (u32)KEY_CLICK_RATE);
        if (event->what == (u32)OP1F_UP) {
            if (!(took_down & bit)) return 0;
            took_down = took_down & ~bit;
            return 1;
        }
        if (event->what != (u32)OP1F_DOWN && event->what != (u32)OP1F_DOWN_SHIFT) return 0;
        int shifted = event->what == (u32)OP1F_DOWN_SHIFT || event->shift;
        int c = -1;
        if (event->key == (u32)KEY_CLICK_RATE) c = shifted ? CLICK_PHASE : CLICK_LOCK;
        else if (!shifted && lock_shown) c = CLICK_GROUP;
        if (c < 0) return 0;
        clicked[c] = clicked[c] + 1;
        took_down = took_down | bit;
        return 1;
    }
    if ((event->what == (u32)OP1F_DOWN || event->what == (u32)OP1F_DOWN_SHIFT) && !known_key(event->key)) {
        strange_key = event->key;
        strange_count = strange_count + 1u;
    }
    return 0;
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
    if (++lock_said <= 24u) op1f_log(3, LOG_FILE, 7, "ringmod: %s -> %d", what, value);
}
static void apply_lock(u32 where) {
    int value = 0, lock = 0;
    if (clicked[CLICK_LOCK] != click_used[CLICK_LOCK]) {
        click_used[CLICK_LOCK] = clicked[CLICK_LOCK];
        if (op1f_more_get(&op1f_card_ringmod, ASK, where, MORE_LOCK, &value) == 0) {
            op1f_more_set(&op1f_card_ringmod, ASK, where, MORE_LOCK, value ? 0 : 1);
            say_lock("blue click: LFO lock (1 locked to the tempo, 0 free)", value ? 0 : 1);
        }
    }
    if (clicked[CLICK_PHASE] != click_used[CLICK_PHASE]) {
        click_used[CLICK_PHASE] = clicked[CLICK_PHASE];
        if (op1f_more_get(&op1f_card_ringmod, ASK, where, MORE_PHASE, &value) == 0) {
            op1f_more_set(&op1f_card_ringmod, ASK, where, MORE_PHASE, value ? RM_PHASE_FREE : RM_PHASE_NOTES);
            say_lock("shift + blue click: PHASE RST (0 FREE, 1 NOTES)", value ? RM_PHASE_FREE : RM_PHASE_NOTES);
        }
    }
    int locked = op1f_more_get(&op1f_card_ringmod, ASK, where, MORE_LOCK, &lock) == 0 && lock;
    if (clicked[CLICK_GROUP] != click_used[CLICK_GROUP]) {
        click_used[CLICK_GROUP] = clicked[CLICK_GROUP];
        if (locked && op1f_more_get(&op1f_card_ringmod, ASK, where, MORE_GROUP, &value) == 0) {
            int to = value >= RM_GROUPS - 1 ? RM_GROUP_NORMAL : value + 1;
            op1f_more_set(&op1f_card_ringmod, ASK, where, MORE_GROUP, to);
            say_lock("ochre click: group (0 normal, 1 dotted, 2 triplet)", to);
        }
    }
    int delta = div_turned - div_used;
    int detents = delta / STEP;                           // STEP is a power of two: a shift, not a division
    if (detents != 0) {
        div_used += detents * STEP;
        if (locked && op1f_more_get(&op1f_card_ringmod, ASK, where, MORE_DIV, &value) == 0)
            op1f_more_set(&op1f_card_ringmod, ASK, where, MORE_DIV, clamp_int(value + detents, 0, RM_DIVS - 1));
    }
}

// The counts since the last frame, applied to the place whose page is up.
static void apply_controls(u32 where, u32 ms) {
    apply_freq(where, ms);
    for (u32 i = 0; i < (u32)KNOBS; ++i) {
        int delta = turned[i] - used[i];
        int steps = delta / STEP;                         // STEP is a power of two: a shift, not a division
        if (steps == 0) continue;
        used[i] += steps * STEP;
        int value = 0;
        if (op1f_more_get(&op1f_card_ringmod, ASK, where, i, &value) != 0) continue;
        if (MORE_HIGH[i] == 1) value = steps > 0 ? 1 : 0;
        else value = clamp_int(value + steps, 0, MORE_HIGH[i]);
        op1f_more_set(&op1f_card_ringmod, ASK, where, i, value);
    }
    apply_lock(where);
    u32 c = clicks;
    if (c != clicks_used) {
        u32 flips = c - clicks_used;
        clicks_used = c;
        int value = 0;
        if ((flips & 1u) && op1f_more_get(&op1f_card_ringmod, ASK, where, MORE_SOURCE, &value) == 0)
            op1f_more_set(&op1f_card_ringmod, ASK, where, MORE_SOURCE, value ? SOURCE_INT : SOURCE_EXT);
    }
}

// ---------------------------------------------------------------- the page (T3)

static const unsigned BLUE = OP1F_COLOUR(0x3c, 0x60, 0x87), OCHRE = OP1F_COLOUR(0x8a, 0x65, 0x3c);
static const unsigned GREY = OP1F_COLOUR(0xa2, 0xa4, 0xa6), RED = OP1F_COLOUR(0xe5, 0x28, 0x17);
static const unsigned WHITE = OP1F_COLOUR(0xcd, 0xd0, 0xc2), BLACK = OP1F_COLOUR(0, 0, 0);
static const unsigned DARK = OP1F_COLOUR(0x30, 0x30, 0x30);
static const unsigned DIM_TEXT = OP1F_COLOUR(0x60, 0x62, 0x64);   // v0.11: PHASE RST while the LFO runs free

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

// The bar on the right, top (v0.8: MIX and DRIVE on the grey knob) or bottom: `lit` of its lines in `lit_colour` from
// the bottom, the rest dark; its label in the knob's colour. 0..100 in.
static void paint_bar(void* canvas, int top, int label, unsigned colour, int value, unsigned lit_colour) {
    paint_word(canvas, RMP_RIGHT_X, top ? RMP_TOP_LABEL_Y : RMP_LOW_LABEL_Y, label, colour, 1);
    int lit = (clamp_int(value, 0, 100) * RMP_BAR_LINES * 656 + 32768) >> 16;   // x / 100 as x * 656 >> 16
    int y0 = RMP_BAR_TOP - (top ? RMP_LOW_VALUE_Y - RMP_TOP_VALUE_Y : 0);
    for (int i = 0; i < RMP_BAR_LINES; ++i) {
        int y = y0 + (RMP_BAR_LINES - 1 - i) * RMP_BAR_PITCH;
        op1f_paint_box(canvas, RMP_BAR_X, y, RMP_BAR_W, 2, C(i < lit ? lit_colour : DARK));
    }
}

// ---- the eye and the lightning (gen_eye.py's and gen_bolt.py's shapes in ringmod_page.h, vector art with soft edges at
// the screen's resolution; red, purple and dark blue only). v0.9 (Krikor):
//   the lids blink at the carrier's rate up to 4 Hz; above, slower again, and not at all from about 1 kHz: too much
//   blinking is ugly. How wide they open: MIX, and wide open towards the top of FREQ, where the inside turns to blood
//   (from 300 Hz to 4 kHz). While switched off: the eye open as MIX sets it, still, and the whole page dimmed to half,
//   as the unit's own effect pages (the unit's "FX OFF" popup comes over it when T3 is pressed);
//   the pupil (a cat's: a dark lens with pointed ends and a violet rim) breathes with the LFO: a thin slit at its
//   bottom, a wide lens at its top; the iris stays in the middle;
//   the red centre disc's size is AMOUNT: a dot at 0, filling the ring at 100;
//   the lightning follows the sound coming in, at once (the drive stage's peak of each block, no lamp release; the
//   level falls by half a frame):
//   power = DRIVE x that level (0..300, as DRIVE x LEVEL before). A rise of the level starts a strike (at most one
//   every STRIKE_GAP frames); while the level holds, the bolts grow out (2 chunks a frame) to the reach it gives and
//   flicker; as it falls they draw back, and they fade out when it is gone. More level, more bolts and farther.
enum { STRIKE_IDLE = 0, STRIKE_LIVE = 1 };
enum { STRIKE_GAP = 4, OPEN_TOP = RME_STAGES - 1, DIM_OFF = 128 };   // v0.9: half, as the unit's own punch page (Krikor's photos)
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
} eye = { 0, 0, 0, 0, 0x2b5e11a7u, 0, 0, STRIKE_IDLE, 0, 0, RMB_LONGEST, 0u, 0, 0, 0, 0 };

static u32 ms_now;                                  // the frame's time (ms), for the blink

static u32 eye_random() { eye.rng = eye.rng * 1664525u + 1013904223u; return eye.rng >> 16; }

// Blinks a second, in tenths, for the carrier's tenths of a hertz: its own up to 4 Hz, then RME_BLINK10 by quarter
// octaves (no division: the octave by shifting, the quarter by comparing); 0 from about 1 kHz.
static u32 blink_tenths(u32 hz10) {
    if (hz10 <= 40u) return hz10 ? hz10 : 1u;
    u32 n = hz10, oct = 0;
    while (n >= 80u && oct < 10u) { n >>= 1; ++oct; }
    u32 q = 4u * oct + (n >= 67u ? 3u : n >= 57u ? 2u : n >= 48u ? 1u : 0u);
    return RME_BLINK10[q > 40u ? 40u : q];
}

// How high the carrier is, 0 .. 256, straight in hertz from 300 Hz to 4 kHz: x / 37,000 as x * 453 >> 16.
static int carrier_heat(u32 hz10) {
    if (hz10 <= 3000u) return 0;
    if (hz10 >= 40000u) return 256;
    return (int)(((hz10 - 3000u) * 453u) >> 16);
}

// The strike's size from DRIVE x level (power 0 .. 300): x / 300 as x * 218 >> 16.
static int strike_count(int power) { return power <= 0 ? 0 : (power * (int)RMB_BOLTS * 218 + 65535) >> 16; }
static int strike_reach(int power) { return power <= 0 ? 0 : 3 + ((power * ((int)RMB_LONGEST - 3) * 218 + 32768) >> 16); }

// One frame of the eye: `hit` is the drive stage's peak since the last frame (volts Q16), `drive` 0..100.
static void eye_step(int on, int mix, u32 hz10, u32 ms, int drive, int hit) {
    ++eye.tick;
    eye.heat = carrier_heat(hz10);
    // how far the lids open between blinks: 3..7 by MIX, wider towards the top of FREQ; a stage every 2 frames
    int base = 3 + ((clamp_int(mix, 0, 100) * 4 * 656 + 32768) >> 16);     // mix / 100 as x * 656 >> 16
    int target = base + (((OPEN_TOP - base) * eye.heat + 128) >> 8);
    if (++eye.step >= 2) {
        eye.step = 0;
        if (eye.open < target) ++eye.open; else if (eye.open > target) --eye.open;
    }
    // the blink: its phase moves by the time since the last frame (at most 50 ms: 100 tenths x 50 x 429,497 < 2^32).
    // With no blink (switched off, or the carrier high), a blink under way ends at 2 a second and the eye stays open.
    u32 dt = eye.tick == 1u ? 0u : ms - eye.ms;
    eye.ms = ms;
    if (dt > 50u) dt = 50u;
    u32 rate = on ? blink_tenths(hz10) : 0u;
    if (rate == 0u && RME_BLINK_SHAPE[eye.blink >> 26] < 256) rate = 20u;
    eye.blink += rate * dt * 429497u;                                // 2^32 / 10,000: tenths a second x ms
    eye.stage = (eye.open * (int)RME_BLINK_SHAPE[eye.blink >> 26] + 128) >> 8;

    // the lightning, from the sound coming in
    int prev = eye.env;
    int down = eye.env >> 1;                                         // half a frame: gone in a few frames
    eye.env = hit > down ? hit : down;
    if (eye.env < 3146) eye.env = 0;                                 // under half the lamp's green: nothing
    int e = eye.env < 132383 ? eye.env : 132383;                    // the LEVEL lamp's red
    int power = on ? (((e >> 8) * clamp_int(drive, 0, 100) * 380) >> 16) : 0;   // 0..300: 517 x 100 x 380 >> 16
    int onset = hit > 6291 && hit > prev + (prev >> 1);              // above the lamp's green, and rising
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
static void paint_iris_shape(void* canvas, int which, const unsigned char* span, unsigned colour) {
    const RmShape* sh = &RME_SHAPE[which];
    const unsigned char* p = RME_RUNS + sh->at;
    for (int r = 0; r < sh->h; ++r) {
        int y = RME_ICY + sh->y + r;                     // the row in the eye's box
        int a = 0, b = 0;
        if (y >= 0 && y < RME_H) { a = span[2 * y]; b = span[2 * y + 1]; }
        int n = *p++;
        for (int i = 0; i < n; ++i) {
            int x = RME_ICX + sh->x + p[0], len = p[1];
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
static void eye_paint(void* canvas, int disc, int slit) {
    const unsigned char* span = RME_SPAN + eye.stage * (RME_H * 2);
    unsigned inside = C(blend(RME_PAL[RME_INSIDE], RME_PAL[RME_BLOOD], eye.heat));
    int picture = page_dim >= 256;
    for (int y = 0; y < RME_H; ++y) {
        int a = span[2 * y], b = span[2 * y + 1];
        if (a >= b) continue;
        op1f_paint_box(canvas, RME_X + a, RME_Y + y, b - a, 1, inside);
        int iy = y - RME_ICY;
        if (!picture || iy < 0 || iy >= RME_IH) continue;
        int l = RME_ICX + RME_IRIS_SPAN[2 * iy], r = RME_ICX + RME_IRIS_SPAN[2 * iy + 1];
        int from = l > a ? l : a, to = r < b ? r : b;
        if (from < to) op1f_paint_block(canvas, RME_X + from, RME_Y + y, to - from, 1, RME_IRIS + iy * RME_IW + (from - RME_ICX), RME_IW, -1);
    }
    if (eye.stage > 0) {
        if (!picture) {
            paint_iris_shape(canvas, RMS_BAND, span, C(RME_PAL[RME_BAND]));
            paint_iris_shape(canvas, RMS_RING, span, C(RME_PAL[RME_RING]));
        }
        paint_iris_shape(canvas, RMS_DISC + disc, span, C(RME_PAL[RME_DISC]));
        paint_iris_shape(canvas, RMS_RIM + slit, span, C(RME_PAL[RME_SLIT]));     // the cat's pupil, its violet rim
        paint_iris_shape(canvas, RMS_SLIT + slit, span, C(RME_PAL[RME_PUPIL]));   // and its dark lens over it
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

static void paint(void* canvas, u32 where, u32 how, u32 shift) {
    int k[KNOBS], m[MORE_COUNT];                          // filled one by one: an array's initialiser may become a memcpy
    k[KNOB_RATE] = 500; k[KNOB_AMOUNT] = 0; k[KNOB_FREQ] = 4000; k[KNOB_MIX] = 100;
    for (u32 i = 0; i < (u32)MORE_COUNT; ++i) m[i] = MORE_START[i];
    int have[KNOBS];
    for (u32 i = 0; i < (u32)KNOBS; ++i) have[i] = op1f_param_heard(&op1f_card_ringmod, ASK, where, i, &k[i]) == 0;
    for (u32 i = 0; i < (u32)MORE_COUNT; ++i) op1f_more_heard(&op1f_card_ringmod, ASK, where, i, &m[i]);   // on failure: the start
    RmValues v = { k[KNOB_FREQ], k[KNOB_MIX], k[KNOB_RATE], k[KNOB_AMOUNT], m[MORE_DRIVE], m[MORE_RANGE], m[MORE_WAVE], m[MORE_OFFSET] };
    char text[12];
    int off = (how & (u32)OP1F_SHOWN_OFF) != 0u;
    page_dim = off ? (int)DIM_OFF : 256;                  // v0.9: dimmed while switched off

    // the base's blank page writes the effect's name at the top centre: the base's 5x7 font at scale 3 from row 12,
    // so down to row 32 (module/build_r6d_cards.cpp, NAME_Y and NAME_SCALE). v0.7: covered down to row 35 (v0.6 and
    // before covered only rows 0 to 19, and the name's lower rows showed). The base's words under it (`no room`,
    // `switched off`, row 44) stay.
    op1f_paint_box(canvas, 0, 0, 480, 36, BLACK);

    // the lightning, then the eye over it
    int lfo = where < (u32)PLACES ? lamp_lfo[where] : 0;
    int source = where < (u32)PLACES ? heard[where] : HEARD_INT;
    int hit = 0;
    if (where < (u32)PLACES) { hit = lamp_hit[where]; lamp_hit[where] = 0; }   // the peak since the last frame
    u32 hz10 = rm_carrier_tenths(&v);
    eye_step(!off, k[KNOB_MIX], hz10, ms_now, m[MORE_DRIVE], hit);
    int lfo_up = clamp_int(lfo, -32767, 32767) + 32768;                       // 1 .. 65535
    int slit = (lfo_up * RME_SLITS) >> 16;                                    // narrow at the LFO's bottom, wide at its top
    int disc = (clamp_int(k[KNOB_AMOUNT], 0, 100) * (RME_DISCS - 1) * 656 + 32768) >> 16;
    bolts_paint(canvas);
    eye_paint(canvas, disc, slit);

    // the values' colours match the eye (v0.7), each by what it does in it:
    //   LFO RATE  the slit's violet, brighter as the slit widens with the LFO
    //   FREQ      the lids' red (the lids blink at the carrier's rate)
    //   AMOUNT    the centre disc's red (its size is AMOUNT)
    //   MIX       the bar's lit lines in reds by how far the lids open
    //   DRIVE     (shift) the lightning's red
    // The input icon, which belongs to the carrier, is in the ring's violet, so that it stands apart from the red
    // crossed socket (no input).
    static const unsigned char OPEN_COLOUR[RME_STAGES] = { RME_DARK_RED, RME_DARK_RED, RME_DARK_RED, RME_DARK_RED,
                                                           RME_MID_RED, RME_MID_RED, RME_LID, RME_DISC };
    unsigned rate_colour = blend(RME_PAL[RME_SLIT], RME_PAL[RME_WHITE_VIOLET], lfo_up >> 9);
    unsigned freq_colour = RME_PAL[RME_LID];
    unsigned amount_colour = RME_PAL[RME_DISC];
    unsigned mix_colour = RME_PAL[OPEN_COLOUR[eye.open]];
    unsigned drive_colour = RME_PAL[RME_DISC];
    unsigned icon_colour = RME_PAL[RME_RING];

    // the four corners: top left the blue knob, top right the grey, bottom left the ochre, bottom right the red (v0.10:
    // as v0.7, the MIX bar bottom right as on the unit's own effects); with shift held, the same knobs' more values
    int lock = m[MORE_LOCK] != 0;
    if (!shift) {
        if (lock) {                                       // v0.11: the division that plays (a slower one past 25 Hz)
            int div = where < (u32)PLACES && lamp_seen[where] && lamp_div[where] >= 0 ? lamp_div[where] : m[MORE_DIV];
            division_text(text, div, m[MORE_GROUP]);
        } else if (have[KNOB_RATE]) hertz_text(text, rm_lfo_tenths(&v)); else text[0] = '-', text[1] = 0;
        paint_slot(canvas, 0, 1, RMW_LFO_RATE, BLUE, text, rate_colour);
        if (have[KNOB_FREQ]) hertz_text(text, hz10); else text[0] = '-', text[1] = 0;
        paint_slot(canvas, 1, 1, RMW_FREQ, GREY, text, freq_colour);
        if (have[KNOB_AMOUNT]) number_text(text, (u32)clamp_int(k[KNOB_AMOUNT], 0, 100)); else text[0] = '-', text[1] = 0;
        paint_slot(canvas, 0, 0, RMW_AMOUNT, OCHRE, text, amount_colour);
        paint_bar(canvas, 0, RMW_MIX, RED, have[KNOB_MIX] ? k[KNOB_MIX] : 0, mix_colour);
    } else {
        paint_word(canvas, RMP_LEFT_X, RMP_TOP_LABEL_Y, RMW_WAVE, BLUE, 0);
        // v0.9 (Krikor): the wave as a picture, and LO / HI in the numerals' size
        op1f_paint_mask(canvas, RMP_LEFT_X, RMP_TOP_VALUE_Y + RMP_WAVE_DY, RMP_WAVE_W, RMP_WAVE_H,
                        m[MORE_WAVE] ? RMP_WAVE_SQR : RMP_WAVE_SINE, RMP_WAVE_W, C(WHITE));
        // v0.11: PHASE RST (shift + a click of blue), FREE or NOTES, beside the wave: white while locked (where it is
        // heard), dark grey while the LFO runs free
        paint_word(canvas, RMP_PHASE_X, RMP_TOP_LABEL_Y, RMW_PHASE, BLUE, 0);
        paint_word(canvas, RMP_PHASE_X, RMP_PHASE_VALUE_Y, m[MORE_PHASE] ? RMW_NOTES : RMW_FREE, lock ? WHITE : DIM_TEXT, 0);
        paint_word(canvas, RMP_RIGHT_X, RMP_TOP_LABEL_Y, RMW_RANGE, GREY, 1);
        paint_number(canvas, RMP_RIGHT_X, RMP_TOP_VALUE_Y, m[MORE_RANGE] ? "HI" : "LO", WHITE, 1);
        number_text(text, (u32)clamp_int(m[MORE_OFFSET], 0, RM_OFFSET_TOP));
        u32 at = 0; while (text[at]) ++at;
        text[at++] = '%'; text[at] = 0;
        paint_slot(canvas, 0, 0, RMW_OFFSET, OCHRE, text, WHITE);
        db_text(text, m[MORE_DRIVE]);                     // v0.11: in dB, the drive stage's gain, in place of the bar
        paint_slot(canvas, 1, 0, RMW_DRIVE, RED, text, drive_colour);
    }

    // under the eye, only with EXT while switched on: the live input's kind as an icon in the ring's violet, or a
    // crossed socket in red while the input is not open (the oscillator plays). Nothing with INT. "off" while off.
    if (!off && m[MORE_SOURCE] == SOURCE_EXT && source != HEARD_INT) {
        int icon = source == HEARD_NO_INPUT ? (int)RMI_CLOSED : input_icon();
        op1f_paint_mask(canvas, 240 - RMP_ICON_SIZE / 2, RMP_ICON_Y, RMP_ICON_SIZE, RMP_ICON_SIZE, RMP_ICON[icon],
                        RMP_ICON_SIZE, icon == (int)RMI_CLOSED ? RED : icon_colour);
    }
    page_dim = 256;
    // v0.9: no word "OFF" of our own any more: the unit draws its own "FX OFF" popup over this page when T3 switches
    // it (the log's "the unit's own popup of screen 81 drawn over the page"), and its own pages only dim (Krikor's
    // photos of punch on and off).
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
        op1f_log(3, LOG_FILE, 3, "ringmod: version 12 ready (The Ring v0.12 BETA by Krikor, %u bytes of state a place: the "
                 "sound in Blackfin assembly, v0.11's to the bit; LFO lock, PHASE RST, Hz, DRIVE in dB)", (u32)sizeof(RmState));
    }
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    u32 how = shown_how, where = shown_where;
    say_page(how, where);
    if (!(how & (u32)OP1F_SHOWN_UP)) {
        for (u32 i = 0; i < (u32)KNOBS; ++i) used[i] = turned[i];   // turns made elsewhere are not ours
        freq_used = freq_turned;
        clicks_used = clicks;
        div_used = div_turned;
        for (u32 c = 0; c < (u32)CLICKS; ++c) click_used[c] = clicked[c];
        lock_shown = 0;
        return;
    }
    ms_now = now->ms;
    apply_controls(where, ms_now);
    int lock = 0;                                         // v0.11: blue turns and ochre clicks are ours while locked
    lock_shown = op1f_more_get(&op1f_card_ringmod, ASK, where, MORE_LOCK, &lock) == 0 && lock;
    check_latency(where, ms_now);
    say_keys_and_input(where);
    if (now->page == &op1f_card_ringmod && now->canvas != 0) paint(now->canvas, where, how, now->shift);
}
