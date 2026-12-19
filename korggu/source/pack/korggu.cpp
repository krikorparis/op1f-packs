// korggu: a chromatic tuner as an effect of the unit's own lists, on a green Vectrex screen. Named for the love of
// Korg's and Boss's pedal tuners. Levels 8 and 10 of the base and base 65's more values (module/build_r6e_card.h);
// it changes no place of the firmware.
//
// v0.2 BETA by Krikor (2026-12-19): THRU by default (Krikor); a red click mutes. v0.1 (2026-12-18, never built): muted
// by default.
//
// What the owner meets:
//   `korggu` in the unit's lists of effects (a sound's shift and T3; the master's on the mixer). It stands on the
//   unit's `punch`: a sound saved with it keeps punch's name and knobs, switched off, and plays dry without the pack.
//   Switched on, it listens and lets the sound through (v0.2: THRU by default); a click of the red knob mutes it,
//   as a Boss pedal tuner does. T3 switches it off. It listens only while its page is on the screen.
//   The four knobs (the unit's LFOs may move them too, which a tuner has little use for):
//     ref        blue    A4, 430.0 .. 450.0 Hz (tenths). On the page the pack turns it itself: a slow turn 0.1 Hz
//                        a detent, a fast one 1 Hz. Shift + a click of the blue knob: back to 440.0
//     transpose  ochre   -12 .. +12 semitones added to the note shown (a Bb instrument: +2; the sound itself
//                        is not changed)
//     gate       grey    0 .. 100: how loud a sound must be to be heard, -80 .. -20 dBFS (0.6 dB a step)
//     speed      red     0 .. 100: how fast the reading follows the sound (0 calm, 100 nervous)
//   On its page:
//     a click of the red knob      THRU / MUTE (kept with the sound; THRU by default from v0.2)
//     a click of the grey knob     the source: SOUND (what goes through the effect) or INPUT (the unit's mic or
//                                  line in, as The Ring's EXT reads it; the radio and USB are not taken)
//     shift + the ochre knob       C D E / DO RE MI
//   The page (korggu_page.h): the note, a needle over +-50 cents, a strobe, the frequency, the deviation to a tenth
//   of a cent, and a burst when the note stays within a cent.
//
// The ear (korggu_pitch.h) runs on the display thread, every second frame, over the last 128 ms the audio thread
// put in the ring: a coarse period by YIN, refined over up to 3400 frames. On a computer (test_pitch.cpp) it names
// the right note in every case from B0 to C#7 and its worst error on steady tones is about 0.13 cent; on the unit the
// sample clock's own accuracy (44,100 a second, as the base's documents say) is the limit.
//
// The live input is read where OS 1.7.3 keeps its input block, as ringmod (The Ring) reads it: from the pack
// `loopback` (github.com/seajaysec/loopback-op1f), not from a document; this pack is built for OS 1.7.3 only.
//   0x119025a0  the input block: 64 frames, left and right interleaved, Q1.31
//   0x11902e48  the input's kind: 0 mic, 1 line in, 2 radio, 3 USB, 4 resampling (only 0 and 1 are taken)
// The unit's own monitoring of the input is the firmware's: MUTE cannot silence it.
//
// The threads: `process` (audio) takes its block to the ring when its place's page is up, and mutes; it reads one
// word the frame function writes (the place listened to) and writes the ring, the ring's count and a word a place.
// The input function only counts turns and clicks. The frame function sets the values, hears, logs and paints.

#include "build_r6e_card.h"
#define KG_ASM                                            // the inner loops by hand in Blackfin assembly
#include "korggu_dsp.h"
#include "korggu_page.h"

typedef unsigned int u32;

enum { ASK = 0, BLOCK_LEVEL_8 = 44, FRAME_LEVEL_4 = 40, INPUT_LEVEL_2 = 36, PLACES = 96, STEP = 1024,
       KEY_CLICK_BLUE = 54, KEY_CLICK_OCHRE = 55, KEY_CLICK_GREY = 56, KEY_CLICK_RED = 57 };
enum { KNOB_REF = 0, KNOB_TRANSPOSE = 1, KNOB_GATE = 2, KNOB_SPEED = 3 };
// the more values, in the recipe's order: never moved, new ones only at the end
enum { MORE_NOTATION = 0, MORE_SOURCE = 1, MORE_MUTE = 2, MORE_COUNT = 3 };
enum { REF_LOW = 4300, REF_HIGH = 4500, REF_START = 4400, NOWHERE = 0xffffffff };
static const int MORE_START[MORE_COUNT] = { 0, KG_SOURCE_SOUND, 0 };   // v0.2: THRU by default
static_assert(sizeof(KgState) <= 16, "the state fits the working memory the recipe asks for");

extern "C" const Op1fCard op1f_card_korggu OP1F_NAMED("op1f_card_korggu");

// ---------------------------------------------------------------- the unit's live input (OS 1.7.3)

#ifndef KG_INPUT_BLOCK                                    // a computer test points these at words of its own
#define KG_INPUT_BLOCK ((const int*)0x119025a0u)
#define KG_INPUT_KIND (*(const volatile u32*)0x11902e48u)
#endif

// ---------------------------------------------------------------- the audio thread

static short ring[KG_RING];
static volatile u32 ring_at;                              // frames written; the ring holds the last KG_RING
static volatile u32 listened = NOWHERE;                   // the place whose page is up (the frame function writes it)
static volatile int heard_kind[PLACES];                   // KG_HEARD_* a place, as its last block found the input

extern "C" void korggu_process(const Op1fEffectBlock* now) OP1F_NAMED("korggu_process");
extern "C" void korggu_process(const Op1fEffectBlock* now) {
    if (now->bytes < (u32)BLOCK_LEVEL_8 || now->state == 0 || now->frames != (u32)KG_FRAMES) return;
    KgState* s = (KgState*)now->state;
    unsigned count = 0;
    const int* more = op1f_more_of_effect(now, &count);
    int source = more && count > (u32)MORE_SOURCE ? more[MORE_SOURCE] : MORE_START[MORE_SOURCE];
    int mute = more && count > (u32)MORE_MUTE ? more[MORE_MUTE] : MORE_START[MORE_MUTE];
    int target = mute ? 0 : (int)KG_UNITY;
    if (now->fresh || s->magic != (u32)KG_MAGIC) { s->magic = (u32)KG_MAGIC; s->gain = target; }
    u32 place = now->place;
    if (place == listened && place < (u32)PLACES) {
        const int* l = now->left;
        const int* r = now->right;
        u32 step = 1;
        int kind = KG_HEARD_SOUND;
        if (source == KG_SOURCE_INPUT) {
            u32 k = KG_INPUT_KIND;
            if (k <= 1u) { l = KG_INPUT_BLOCK; r = KG_INPUT_BLOCK + 1; step = 2; kind = k ? KG_HEARD_LINE : KG_HEARD_MIC; }
            else kind = KG_HEARD_NO_INPUT;
        }
        if (kind != KG_HEARD_NO_INPUT) {
            u32 at = ring_at;
            kg_take(ring + (at & (u32)KG_RING_MASK), l, r, step);   // at is a multiple of 64: no wrap in a block
            ring_at = at + (u32)KG_FRAMES;
        }
        heard_kind[place] = kind;
    }
    kg_gain(s, now->left, now->right, target);
}

// ---------------------------------------------------------------- the knobs and keys on the page

static volatile u32 shown_where, shown_how;

extern "C" void korggu_shown(unsigned where, unsigned how) OP1F_NAMED("korggu_shown");
extern "C" void korggu_shown(unsigned where, unsigned how) {
    shown_where = where;
    shown_how = how;
}

// Counts written by the input function only; the frame function keeps what it used.
static volatile int ref_turned, notation_turned;
static int ref_used, notation_used;
enum { CLICK_REF = 0, CLICK_SOURCE = 1, CLICK_MUTE = 2, CLICKS = 3 };
static volatile int clicked[CLICKS];
static int click_used[CLICKS];
static volatile u32 took_down;                            // the click keys whose down the page took, a bit each

extern "C" int korggu_input(const Op1fInput* event) OP1F_NAMED("korggu_input");
extern "C" int korggu_input(const Op1fInput* event) {
    if (event->bytes < (u32)INPUT_LEVEL_2 || !event->mine) return 0;
    if (event->what == (u32)OP1F_TURN) {
        if (event->key == (u32)KNOB_REF && !event->shift) { ref_turned += event->turn; return 1; }
        if (event->key == (u32)KNOB_TRANSPOSE && event->shift) { notation_turned += event->turn; return 1; }
        return 0;                                         // the unit turns the rest
    }
    if (event->key < (u32)KEY_CLICK_BLUE || event->key > (u32)KEY_CLICK_RED) return 0;
    u32 bit = 1u << (event->key - (u32)KEY_CLICK_BLUE);
    if (event->what == (u32)OP1F_UP) {
        if (!(took_down & bit)) return 0;
        took_down = took_down & ~bit;
        return 1;
    }
    if (event->what != (u32)OP1F_DOWN && event->what != (u32)OP1F_DOWN_SHIFT) return 0;
    int shifted = event->what == (u32)OP1F_DOWN_SHIFT || event->shift;
    int c = -1;
    if (event->key == (u32)KEY_CLICK_BLUE && shifted) c = CLICK_REF;
    else if (event->key == (u32)KEY_CLICK_GREY && !shifted) c = CLICK_SOURCE;
    else if (event->key == (u32)KEY_CLICK_RED && !shifted) c = CLICK_MUTE;
    if (c < 0) return 0;
    clicked[c] = clicked[c] + 1;
    took_down = took_down | bit;
    return 1;
}

static const char LOG_FILE[] = "op1f/korggu.cpp";         // the log shows "korggu"

// REF turned on the page: a detent is 0.1 Hz, or 1 Hz when three or more detents came within 120 ms.
static struct { u32 ms[4]; u32 at; } spin;
static int ref_set[PLACES];                               // REF as the pack last set it, a place each

static void flip_more(u32 where, int index) {
    int value = 0;
    if (op1f_more_get(&op1f_card_korggu, ASK, where, (u32)index, &value) == 0)
        op1f_more_set(&op1f_card_korggu, ASK, where, (u32)index, value ? 0 : 1);
}

static void apply_controls(u32 where, u32 ms) {
    int delta = ref_turned - ref_used;
    int detents = delta / STEP;                           // STEP is a power of two: a shift, not a division
    if (detents) {
        ref_used += detents * STEP;
        spin.ms[spin.at & 3u] = ms;
        ++spin.at;
        int fast = spin.at >= 3u && ms - spin.ms[(spin.at - 3u) & 3u] <= 120u;
        int value = REF_START;
        if (op1f_param_get(&op1f_card_korggu, ASK, where, KNOB_REF, &value) == 0) {
            // the value comes back through the stock knob's word and may be a step off what was set: go on from
            // what the pack set while the two agree within 2 steps (The Ring's FREQ, v0.9)
            if (where < (u32)PLACES && value - ref_set[where] <= 2 && ref_set[where] - value <= 2 && ref_set[where]) value = ref_set[where];
            int to = kg_clamp(value + detents * (fast ? 10 : 1), REF_LOW, REF_HIGH);
            if (where < (u32)PLACES) ref_set[where] = to;
            op1f_param_set(&op1f_card_korggu, ASK, where, KNOB_REF, to);
        }
    }
    int nd = notation_turned - notation_used;
    if (nd / STEP) {
        notation_used += (nd / STEP) * STEP;
        flip_more(where, MORE_NOTATION);
    }
    for (int c = 0; c < CLICKS; ++c) {
        if (clicked[c] == click_used[c]) continue;
        click_used[c] = clicked[c];                       // each click counts once, however many came
        if (c == CLICK_REF) {
            if (where < (u32)PLACES) ref_set[where] = REF_START;
            op1f_param_set(&op1f_card_korggu, ASK, where, KNOB_REF, REF_START);
        } else {
            flip_more(where, c == CLICK_SOURCE ? MORE_SOURCE : MORE_MUTE);
        }
    }
}

// ---------------------------------------------------------------- the ear and the page, on the display thread

static KgWork work;                                       // the snapshot (work.x) and the ear's sums
static KgView view;
static u32 cap_start, last_heard_at, frames_shown;

static inline u32 cycles_now() {
#if defined(__bfin__)
    u32 c;
    __asm__ volatile("%0 = CYCLES;" : "=d"(c));
    return c;
#else
    return 0;
#endif
}

// the log: a line when the page comes or goes, a line every ~10 s while it is up and on (the ear's and the page's
// cycles), and the first notes locked in tune
static struct { u32 said, lines, frames, hears, hear_max, hear_sum, paint_max, paint_sum, locks; int last_lock; } lg;

static void say_page(u32 how, u32 where) {
    u32 said = (how & (u32)OP1F_SHOWN_UP) ? ((how & 3u) | ((where & 127u) << 4)) : 0u;
    if (said == lg.said) return;
    lg.said = said;
    if (++lg.lines > 24u) return;
    if (how & (u32)OP1F_SHOWN_UP)
        op1f_log(3, LOG_FILE, 1, "korggu: its page is on the screen for place %u, switched %s", where, (how & (u32)OP1F_SHOWN_OFF) ? "off" : "on");
    else
        op1f_log(3, LOG_FILE, 2, "korggu: its page is no longer on the screen");
}

static void say_cost() {
    if (++lg.frames < 600u) return;                       // about 10 s
    if (lg.lines < 60u && lg.hears) {
        ++lg.lines;
        op1f_log(3, LOG_FILE, 3, "korggu: these 600 frames: %u hearings, %u cycles at most, %u on average; the page %u "
                 "cycles at most, %u on average", lg.hears, lg.hear_max, kg_udiv(lg.hear_sum, lg.hears) << 4, lg.paint_max,
                 kg_udiv(lg.paint_sum, 600u) << 4);
    }
    lg.frames = 0; lg.hears = 0; lg.hear_max = 0; lg.hear_sum = 0; lg.paint_max = 0; lg.paint_sum = 0;
}

static void say_lock(const KgValues* k) {
    if (view.lock != KG_LOCK_FRAMES || view.note == lg.last_lock) return;
    lg.last_lock = view.note;
    if (++lg.locks > 12u) return;
    op1f_log(3, LOG_FILE, 4, "korggu: in tune: note %d (MIDI, concert pitch), %d hundredths of a cent, %u tenths of a hertz, "
             "A4 = %d tenths", view.note, view.dev, view.hz10, k->ref10);
}

static void hear(const KgValues* k) {
    u32 at = ring_at;
    if (at - cap_start < (u32)KG_SNAP || at == last_heard_at) return;
    last_heard_at = at;
    u32 t0 = cycles_now();
    u32 from = at - (u32)KG_SNAP;
    for (u32 i = 0; i < (u32)KG_SNAP; ++i) work.x[i] = ring[(from + i) & (u32)KG_RING_MASK];
    KgHeard h;
    kg_hear(&work, work.x, k->ref10, KG_GATE_PEAK[kg_clamp(k->gate, 0, 100)], &h);
    kg_view_heard(&view, &h, k->speed);
    u32 spent = cycles_now() - t0;
    ++lg.hears; lg.hear_sum += spent >> 4; if (spent > lg.hear_max) lg.hear_max = spent;   // the sum in 16ths
}

static u32 started;

extern "C" void korggu_frame(const Op1fFrame* now) OP1F_NAMED("korggu_frame");
extern "C" void korggu_frame(const Op1fFrame* now) {
    if (!started) {
        started = 1;
        op1f_log(3, LOG_FILE, 5, "korggu: version 2 ready (Korggu v0.2 BETA by Krikor: a chromatic tuner, THRU by default, %u "
                 "bytes of state a place, %u bytes of ring and ear)", (u32)sizeof(KgState), (u32)(sizeof(ring) + sizeof(work)));
    }
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    u32 how = shown_how, where = shown_where;
    say_page(how, where);
    if (!(how & (u32)OP1F_SHOWN_UP)) {
        listened = NOWHERE;
        ref_used = ref_turned; notation_used = notation_turned;
        for (int c = 0; c < CLICKS; ++c) click_used[c] = clicked[c];
        frames_shown = 0;
        return;
    }
    if (listened != where || frames_shown == 0) {         // a new place, or the page back: the ring starts again
        listened = where;
        cap_start = ring_at;
        kg_view_reset(&view);
    }
    ++frames_shown;
    apply_controls(where, now->ms);

    KgValues k;
    const Op1fEffect* effect = (const Op1fEffect*)op1f_card_korggu.asks[ASK].what;
    int v[4];
    for (u32 i = 0; i < 4u; ++i) {
        v[i] = effect->params[i].start;
        op1f_param_heard(&op1f_card_korggu, ASK, where, i, &v[i]);
    }
    k.ref10 = kg_clamp(v[KNOB_REF], REF_LOW, REF_HIGH);
    k.transpose = v[KNOB_TRANSPOSE];
    k.gate = v[KNOB_GATE];
    k.speed = v[KNOB_SPEED];
    int m[MORE_COUNT];
    for (int i = 0; i < MORE_COUNT; ++i) {
        m[i] = MORE_START[i];
        op1f_more_get(&op1f_card_korggu, ASK, where, (u32)i, &m[i]);
    }
    k.notation = m[MORE_NOTATION];
    k.source = m[MORE_SOURCE];
    k.mute = m[MORE_MUTE];
    k.on = !(how & (u32)OP1F_SHOWN_OFF);
    k.heard = k.source == KG_SOURCE_INPUT && where < (u32)PLACES ? heard_kind[where] : KG_HEARD_SOUND;
    if (k.source == KG_SOURCE_INPUT && k.heard == KG_HEARD_SOUND) k.heard = KG_HEARD_MIC;   // before the first block
    k.waiting = ring_at - cap_start < (u32)KG_SNAP;

    if (k.on && (frames_shown & 1u)) hear(&k);
    kg_view_frame(&view, &k);
    say_lock(&k);
    if (now->page == &op1f_card_korggu && now->canvas != 0) {
        u32 t0 = cycles_now();
        kg_paint(now->canvas, &view, &k);
        u32 spent = cycles_now() - t0;
        lg.paint_sum += spent >> 4;                        // in 16ths, so 600 frames fit a word
        if (spent > lg.paint_max) lg.paint_max = spent;
    }
    say_cost();
}
