// illusions: an Ensoniq Mirage voice (from Illusions) as a synth engine of the OP-1 Field (open-field level 9/10).
// Made for OS 1.7.3 with open-field's base; it names no address of the unit's and changes no place of the firmware.
// v0.1 (2026-12-16), v0.2 (2026-12-17: a sound of its own, so the unit's sound list reaches it), v0.3 (2026-12-17:
// Krikor's controls after the first unit test), v0.4 (2026-12-17: each layer's VOLUME, TUNE and PLAY MODE on the shift
// page, erase a layer, the wave outside start..end greyed), v0.5 (2026-12-17: a stereo cut imported as a mono layer,
// L + R, L or R, chosen in the INPUT view; erase puts all the layer's values back to their starts; the shift page's
// turns logged), v0.6 (2026-12-17: CPU, no change to the sound: a voice at rest once it has rung out, the fade's
// test out of the sample loop), v0.7 (2026-12-17: the filter stages truncate, no feedback at RESO 0), v0.8 (2026-12-17:
// CPU, no change to the sound: the render's sample loop by hand in Blackfin assembly, illusions_filt_bfin.h), v0.9
// (2026-12-17: the page: the wave at the layer's VOLUME, LOOP shows its points with the loop off, shift + red switches
// LOOP / EDIT, TUNE's speed over ~130 ms with semitones on the grid when fast), v0.10 (2026-12-17: PLAY MODE fwd, bwd,
// fwdbwd; layer 2 without its sample plays layer 1's way; each loop's crossfade (LOOP: ochre click); TUNE a semitone a
// detent, a cent with the grey knob pressed; the markers in the knobs' colours, the loop's dotted and always shown; layer 2
// empty drawn as a line; SAMPLE RATE shown as set), v0.11 (2026-12-17: the shift page's ochre TUNE (shift + ochre click:
// fine), grey VOLUME; the red click goes main -> EDIT -> LOOP -> main; shift + red in LOOP: the fades; the crossfade drawn
// as ramps, its length in ms), v0.12 (2026-12-17: the crossfade's zone shaded in the shape of its ramp, under a thin ramp line), v0.13 (2026-12-17: oscillator 2 as the Mirage's, from Illusions: OSC2 DETUNE 0-99 = [33] on
// its frequency word, its start 4-5 DOC frames after oscillator 1, its slot 2 us after oscillator 1's), v0.14 (2026-12-17: the page in skin H
// "Shibuya, impossible", held from frame to frame and repainted only where it changes, the waves drawn as the Illusions
// plugin draws them; render counts its sounding blocks and notes for it, the sound unchanged), v0.15 (2026-12-17: SAMPLE
// RATE turned the other way (clockwise: a higher rate); OUTPUT gain 0..+24 dB after the coupling, held at full scale
// (main view: shift + red click, red knob); the loop end zoomed shows the loop's join), v0.16 (2026-12-18: the freespace page (graphics/freespace, anim_B3): a plain
// page, the panes taller and closer, the layer labels upright at the left, each layer's sample info inside its pane's
// top right, values and names lower and spread to the sides, a pixel-art Escher building with six little people in the
// middle; skin H gone; the sound unchanged), by Krikor.
//
// What the owner meets: `illusions` in the unit's engine list (shift and T1 on a synth sound). Each voice plays two
// layers of 8-bit wavesamples through the Mirage's DOC, its voice line and its CEM3328 filter (filter G, with
// resonance and full compensation, the Mirage's cutoff range and resonance range; key tracking fixed at 2, the middle).
//   Knobs:          FREQ (blue) 0-99, RESO (ochre) 0-40, OSC2 DETUNE (grey, layer 2, 0-99: v0.13 the Mirage's [33], an offset on its frequency word),
//                   LAYER MIX (red) 0 layer 1 .. 50 both .. 100 layer 2
//   shift + knobs:  SAMPLE RATE (blue: the Mirage's sample time 30-99 us = 33.3-10.1 kHz, for the next drop); v0.4, for
//                   the drop layer: VOLUME (ochre: -inf, -48..+24 dB before the voice line), TUNE (grey: -1200..+1200
//                   cents, a slow turn a cent, a fast one a semitone), PLAY MODE (red: fwd, bwd, pp fwd, pp bwd, trig)
//   shift + grey click, twice within 3 s: the drop layer erased (the sound forgets its file; the file stays)
//   Drop on the page: the clip lifted from tape goes into the drop layer (a click of the grey knob switches it between
//   1 and 2, shown on the page), through the Mirage's sampling path at SAMPLE RATE. Layer 2 without a drop of its own
//   plays layer 1's sample. A click of the red knob opens LOOP: the four knobs set layer 1's loop start and end and
//   layer 2's (in pages of 256 frames, as the Mirage's), a click of the blue / grey knob turns layer 1's / 2's loop on
//   or off, a click of the red knob closes LOOP. shift + red click opens EDIT: each layer's start and end. In both, shift
//   + knob moves a frame a step with the wave zoomed. shift + a click of the blue knob opens DRIVE: the blue knob sets
//   DRIVE (0..+30 dB into the Mirage's input, for the next drop; v0.3: 0 = v0.2's +12); a blue click closes it. All of
//   it kept with the sound (more values).
// The unit's envelope, velocity, play modes, effects and LFOs work as on any engine.
//
// Threads: `illusions_render` runs on the audio thread (no call, no division, no float); the import, the files and
// the page run in the frame function, a part a frame. They share single words only: each layer's frames, channels and
// sample time (frames written 0 first and last after the rest), and the drop's quiet flag a sound.
#include "build_r6e_card.h"
#define IL_ASM                                              // v0.8: the render by hand on the unit (illusions_filt_bfin.h)
#include "illusions_dsp.h"
#include "illusions_filt_bfin.h"
#include "illusions_fs.h"                                 // v0.16: the freespace building (graphics/freespace/gen_fs_data.py)

typedef unsigned int u32;
typedef unsigned char u8;

extern "C" const Op1fCard op1f_card_illusions OP1F_NAMED("op1f_card_illusions");

enum { ASK_ENGINE = 0, ASK_MEMORY = 1, FOLDER = 0, SLOTS = 8, LAYERS = 2, FRAMES = 128 };
enum { P_FREQ = 0, P_RESO = 1, P_DETUNE = 2, P_MIX = 3, P_RATE = 4, PARAMS = 5 };
enum { KEY_TRACK = 2 };                                   // the Mirage's key tracking, fixed at the middle of its 0..4
// More values, ten a layer (layer 2's at +10): positions in frames = page x 256 + fine (pages: the Mirage's, of 256 frames)
enum { F_LOOP = 0, F_LSTART = 1, F_LEND = 3, F_START = 5, F_END = 7, F_FILE = 9, PER_LAYER = 10, M_DRIVE = 20 };
// v0.4: three more a layer behind DRIVE (added at the end: a sound keeps its values by number): VOLUME (0 -inf, 1..73 =
// -48..+24 dB, 49 = 0 dB), TUNE (cents), PLAY MODE (v0.10: 0 fwd, 1 bwd, 2 fwdbwd; see mode_of)
enum { M_LAYER_V4 = 21, V_VOL = 0, V_TUNE = 1, V_MODE = 2, PER_LAYER_V4 = 3 };
// v0.5: how a stereo cut comes into a layer (always mono since v0.5: a stereo voice costs about twice a mono one, and
// five of them filled the unit's audio block): 0 L + R, 1 L, 2 R
enum { M_FOLD = 27, FOLD_MIX = 0, FOLD_L = 1, FOLD_R = 2, MORES_V5 = 28 };
// v0.10: each layer's loop crossfade, 0..100 % of the loop (LOOP: an ochre click turns the loop starts' knobs to them)
enum { M_FADE = 28, MORES_V10 = 30 };
// v0.15: the sound's OUTPUT gain, 0..+24 dB a dB a step (an older sound has none: 0 dB)
enum { M_OUT = 30, MORES_V15 = 31, OUT_DB_MOST = 24 };
// v0.17 (Krikor): AUTO PAN 0..100 (INPUT view, grey knob): each note that begins takes the next of 8 places, as the
// Illusions plugin's PAN ROTATE (the Ensoniq 1987 stereo circuit's voice places); 0 = off (both sides as before)
enum { M_PAN = 31, MORES_V17 = 32, PAN_MOST = 100 };
// v0.18 (Krikor): oscillator 2 modulating oscillator 1 (INPUT, the advanced page: red knob the amount, 0 off; shift + red
// click the type: ring, fm, am (the DOC's), sync; see IL_MOD_ in illusions_dsp.h)
enum { M_MOD = 32, M_MODT = 33, MORES = 34, MOD_MOST = 100 };
// v0.10 (Krikor): three PLAY MODEs, fwd / bwd / fwdbwd (sampler style: with a loop on, from start / from end, then the loop;
// fwdbwd back and forth in the loop). Values 3 (pp bwd) and 4 (trig) of older sounds play fwdbwd and fwd.
enum { N_MODES = 3 };
// v0.15 (Krikor): SAMPLE RATE turned clockwise raises the rate. The value (30..99) is kept as before; the sample time it
// stands for is 129 - value us (value 99: 30 us, 33.3 kHz; 30: 99 us, 10.1 kHz). A sound saved before v0.15 comes back
// with the other rate for its next drop (its layers keep their own).
static inline int rate_st(int value) { return 129 - il_clamp(value, 30, 99); }
static inline u32 mode_of(int m) { return m == 1 ? (u32)IL_BWD : (m == 2 || m == 3) ? (u32)IL_PPF : (u32)IL_FWD; }
static inline int mode_index(int m) { return m == 1 ? 1 : (m == 2 || m == 3) ? 2 : 0; }
static inline u32 vi(u32 layer, u32 field) { return (u32)M_LAYER_V4 + layer * (u32)PER_LAYER_V4 + field; }
enum { M_ID1 = F_FILE, M_ID2 = PER_LAYER + F_FILE };
static inline u32 mi(u32 layer, u32 field) { return layer * (u32)PER_LAYER + field; }
static inline u32 pos_of(const int* more, u32 layer, u32 field) {     // the page and the fine value as one frame
    return ((u32)il_clamp(more[mi(layer, field)], 0, 4095) << 8) + (u32)il_clamp(more[mi(layer, field) + 1u], 0, 255);
}
enum { KEY_LIFT = 10, KEY_DROP = 11, CLICK_BLUE = 54, CLICK_OCHRE = 55, CLICK_GREY = 56, CLICK_RED = 57, TURN_STEP = 1024 };
// A layer's region of the working memory: a 16-byte header (the file's), then the codes. 400,000 codes at most: the
// unit's longest clip (529,200 mono frames at 44.1 kHz, or 264,600 stereo) at the fastest rate (33.3 kHz).
enum { HEAD = 16, CODES_MOST = 400128, REGION = 401408 };
enum { BLOCK_LEVEL_9 = 52, FRAME_LEVEL_4 = 40, INPUT_LEVEL_4 = 40, SAMPLE_BYTES = 36 };
enum { FEED_FRAME = 2048, CODES_FRAME = 1600 };          // clip samples imported a frame; codes they give at most

// ---------------------------------------------------------------- what render shares with the frame function
static volatile u32 lay_frames[SLOTS * LAYERS], lay_stereo[SLOTS * LAYERS], lay_st[SLOTS * LAYERS];
static volatile u32 lay_nq[SLOTS * LAYERS];                // v0.19: the layer's gain to full scale as a modulator (32768 / its peak)
static u8* volatile pool;                                 // the working memory, once the base gives it
static volatile u32 quiet[SLOTS];
static volatile u32 pan_next[SLOTS];                      // v0.17: render only: where the next note looks for a place (0..7)
static const IlVoice* place_owner[SLOTS][8];              // v0.17: render only: the voice that last took each place
static volatile u32 skin_sounding[SLOTS], skin_notes[SLOTS];   // v0.14: render -> page: blocks sounding from a sample, notes begun
static u32 imports_done;                                  // v0.14: layers put in place (the page's check words)                         // a drop is under way on that sound: its voices fade out

static inline u8* region(u32 slot, u32 layer) { return pool + (slot * 2u + layer) * (u32)REGION; }

// A layer's start and end (end: the last frame played) and its loop (on, start, last frame), from the more values.
static void spans_of(const int* more, u32 count, u32 layer, u32 frames, IlLayer* L) {
    L->loop_start = L->loop_end = 0; L->play_start = 0; L->play_end = frames;
    if (count < (u32)MORES_V5 || frames == 0) return;
    u32 s = pos_of(more, layer, F_START), e = pos_of(more, layer, F_END) + 1u;
    if (e > frames) e = frames;
    if (s >= e) s = e - 1u;
    L->play_start = s; L->play_end = e;
    if (!more[mi(layer, F_LOOP)]) return;
    u32 ls = pos_of(more, layer, F_LSTART), le = pos_of(more, layer, F_LEND) + 1u;
    if (le > e) le = e;
    if (ls < s) ls = s;
    if (ls < le) { L->loop_start = ls; L->loop_end = le; }
}

extern "C" void illusions_render(const Op1fVoiceBlock* now) OP1F_NAMED("illusions_render");
extern "C" void illusions_render(const Op1fVoiceBlock* now) {
    int* out = now->out;
    IlVoice* v = (IlVoice*)now->state;
    u8* mem = pool;
    if (now->bytes < (u32)BLOCK_LEVEL_9 || v == 0) { for (u32 k = 0; k < 2u * (u32)FRAMES; ++k) out[k] = 0; return; }
    if (now->events & (u32)OP1F_VOICE_FRESH) { u32* w = (u32*)v; for (u32 i = 0; i < (u32)(sizeof(IlVoice) / 4); ++i) w[i] = 0; }
    const u32 slot = now->slot & 7u;
    const int* value = now->values;
    unsigned count = 0;
    const int* more = op1f_more_of_voice(now, &count);
    IlBlock b;
    b.step = now->step; b.freq = value[P_FREQ]; b.res = value[P_RESO]; b.track = KEY_TRACK; b.mix = value[P_MIX];
    b.detune = value[P_DETUNE]; b.quiet = quiet[slot] ? 1 : 0;
    b.mod_amt = count > (u32)M_MODT ? il_clamp(more[M_MOD], 0, MOD_MOST) : 0; b.mod_type = count > (u32)M_MODT ? more[M_MODT] : 0;   // v0.18
    for (u32 l = 0; l < (u32)LAYERS; ++l) {
        const u32 at = slot * 2u + l;
        const u32 frames = mem ? lay_frames[at] : 0u;      // frames first: 0 while the frame function rewrites the layer
        IlLayer* L = &b.layer[l];
        L->data = frames ? mem + at * (u32)REGION + (u32)HEAD : 0; L->frames = frames; L->stereo = lay_stereo[at]; L->st = lay_st[at];
        L->nq = lay_nq[at];                                   // v0.19
        spans_of(more, count, l, frames, L);
        const int v4 = count >= (u32)MORES_V5;                // v0.4's values (0 dB, 0 cents, FWD without them)
        L->mode = v4 ? mode_of(more[vi(l, V_MODE)]) : (u32)IL_FWD;
        L->fade = count >= (u32)MORES_V10 ? (u32)il_clamp(more[M_FADE + l], 0, 100) : 0u;   // v0.10
        b.vol[l] = v4 ? il_clamp(more[vi(l, V_VOL)], 0, 73) : 49;
        b.tune[l] = v4 ? il_clamp(more[vi(l, V_TUNE)], -1200, 1200) : 0;
    }
    if (b.layer[1].frames == 0)                           // layer 2 without a drop of its own: osc 2 plays the same wavesample
        il_copy(&b.layer[1], &b.layer[0], sizeof b.layer[0]);   // (v0.10: its loop, crossfade and PLAY MODE too; its own VOLUME, TUNE)
    for (u32 l = 0; l < (u32)LAYERS; ++l)                 // TRIG: from start to end, the loop left aside
        if (b.layer[l].mode == (u32)IL_TRIG) b.layer[l].loop_start = b.layer[l].loop_end = 0;   // (no longer chosen: v0.10)
    if (now->events & (u32)OP1F_VOICE_BEGINS) {
        skin_notes[slot] = skin_notes[slot] + 1u;           // v0.14: the page's glow and screens
        {   // v0.17: AUTO PAN: the next place not held by a note still sounding on another voice (its release too), so a
            // chord with a long decay never shares a place; all 8 held: the next in turn
            u32 p = pan_next[slot];
            for (u32 k = 0; k < 8u; ++k, p = (p + 1u) & 7u) {
                const IlVoice* o = place_owner[slot][p];
                if (!o || o == v || !o->sounding || (o->pan[0] & 7u) != p) break;
            }
            v->pan[0] = p; place_owner[slot][p] = v; pan_next[slot] = (p + 1u) & 7u;
        }
        il_begin(v, quiet[slot] ? 1 : 0, il_start_of(&b.layer[0]), il_start_of(&b.layer[1]));
        v->dir[0] = il_dir_of(&b.layer[0]); v->dir[1] = il_dir_of(&b.layer[1]);
    }
    il_render(v, &b, out, FRAMES);
    {   // v0.15 (Krikor): OUTPUT, 0..+24 dB after the coupling capacitor, held at full scale (a hard limit, no soft knee)
        // (the same left and right as il_render's mono: out[2k] == out[2k + 1] when no layer is stereo)
        // 256 x 10^(dB / 20); the limit: the most |x| whose (x >> 8) x gain stays within 2^31 - 1 (a multiple of 256)
        static const int OUT_Q8[OUT_DB_MOST + 1] = {256, 287, 322, 362, 406, 455, 511, 573, 643, 722, 810, 908, 1019, 1144, 1283, 1440, 1615, 1812, 2033, 2282, 2560, 2872, 3223, 3616, 4057};
        static const int OUT_LIM[OUT_DB_MOST + 1] = {2147483392, 1915525376, 1707315968, 1518662400, 1354078208, 1208254464, 1075843072, 959433984, 854985472, 761434624, 678710784, 605457920, 539505152, 480555776, 428492288, 381774848, 340406016, 303397120, 270415872, 240909568, 214748160, 191419136, 170572544, 152034048, 135507712};
        const int db = count > (u32)M_OUT ? il_clamp(more[M_OUT], 0, OUT_DB_MOST) : 0;
        const int w = count > (u32)M_PAN ? il_clamp(more[M_PAN], 0, PAN_MOST) : 0;   // v0.17: AUTO PAN
        const int st = (b.layer[0].stereo && b.layer[0].frames) || (b.layer[1].stereo && b.layer[1].frames);
        if (db && st) {                                   // held first (min / max, no branch), then x >> 8 times the gain
            const int q = OUT_Q8[db], lim = OUT_LIM[db];
            for (u32 k = 0; k < 2u * (u32)FRAMES; ++k) { int x = out[k]; x = x > lim ? lim : x; x = x < -lim ? -lim : x; out[k] = (x >> 8) * q; }
        } else if (db && !w) {                            // mono: both sides the same
            const int q = OUT_Q8[db], lim = OUT_LIM[db];
            for (u32 k = 0; k < 2u * (u32)FRAMES; k += 2u) {
                int x = out[k]; x = x > lim ? lim : x; x = x < -lim ? -lim : x; x = (x >> 8) * q; out[k] = x; out[k + 1] = x;
            }
        } else if (w && !st) {                            // v0.17: AUTO PAN (with OUTPUT): each side its own gain, held at full scale
            // The Illusions plugin's places (stereoConductances, the nominal unit's resistors, equal power: a centred voice at
            // the mono level on each side), Q14; AUTO PAN 100 = the plugin's WIDTH 1, in between from 1 (both sides as
            // without AUTO PAN) to the place's gain. Gains and limits worked out again only when the place or a value changes.
            static const int PAN_L14[8] = {15601, 10690, 19584, 22021, 12384, 20557, 17131, 7207};
            static const int PAN_R14[8] = {17131, 20557, 12384, 7207, 19584, 10690, 15601, 22021};
            const u32 place = v->pan[0] & 7u, key = 1u | ((u32)db << 1) | ((u32)w << 6) | (place << 13);
            if (v->pan[1] != key) {
                const int wq = (w * 10486) >> 10;             // Q10: 100 -> 1024
                const int gl = 16384 + (((PAN_L14[place] - 16384) * wq) >> 10), gr = 16384 + (((PAN_R14[place] - 16384) * wq) >> 10);
                const il_u32 ql = (il_u32)((OUT_Q8[db] * gl + 8192) >> 14), qr = (il_u32)((OUT_Q8[db] * gr + 8192) >> 14);
                v->pan[2] = ql; v->pan[3] = qr;
                v->pan[4] = ql > 256u ? il_udiv(0x7fffffffu, ql) << 8 : 0x7fffff00u;   // a gain under 1 needs no hold
                v->pan[5] = qr > 256u ? il_udiv(0x7fffffffu, qr) << 8 : 0x7fffff00u;
                v->pan[1] = key;
            }
            const int ql = (int)v->pan[2], qr = (int)v->pan[3], ll = (int)v->pan[4], lr = (int)v->pan[5];
            for (u32 k = 0; k < 2u * (u32)FRAMES; k += 2u) {
                const int x = out[k];
                int a = x > ll ? ll : x; a = a < -ll ? -ll : a;
                int c = x > lr ? lr : x; c = c < -lr ? -lr : c;
                out[k] = (a >> 8) * ql; out[k + 1] = (c >> 8) * qr;
            }
        }
    }
    if (v->sounding && (b.layer[0].frames || b.layer[1].frames)) skin_sounding[slot] = skin_sounding[slot] + 1u;   // v0.14: the page's crystal
}

// ---------------------------------------------------------------- the page's shared words (input -> frame)
static volatile u32 shown_where = 8, shown_how;
enum { VIEW_NONE = 0, VIEW_LOOP = 1, VIEW_EDIT = 2, VIEW_INPUT = 3 };
static u32 field_of(u32 view, u32 knob) { return view == (u32)VIEW_EDIT ? ((knob & 1u) ? (u32)F_END : (u32)F_START) : ((knob & 1u) ? (u32)F_LEND : (u32)F_LSTART); }
static volatile int loop_view;                            // the view up: none, LOOP (red click), EDIT (shift + red click), INPUT (shift + blue click: DRIVE)
static volatile int turned[4], turned_fine[4];            // LOOP / EDIT: knob turns, without and with shift
static int turned_used[4], turned_fine_used[4];
static volatile int turned_shift[4];                      // v0.4: the main view with shift: ochre, grey, red turns
static int turned_shift_used[4];
static volatile u32 tune_fine;                            // v0.11: shift + ochre click: the shift page's TUNE a cent a detent (again: semitones)
static volatile u32 out_edit = 1;                         // v0.15: the main view's red knob sets OUTPUT (v0.17: the start; a red click: LAYER MIX)
static volatile int turned_out;
static int turned_out_used;
static volatile u32 mod_clicks;                           // v0.18: INPUT: shift + red clicks (the modulation's type)
static u32 mod_clicks_used;
static volatile u32 fade_edit;                            // v0.10: LOOP: the loop starts' knobs (blue, grey) set the fades (v0.11: shift + red click)
static volatile u32 erase_clicks;                         // v0.4: shift + grey clicks on the main view
static volatile u32 turns_seen, turns_shift_seen;         // v0.5: ochre / grey / red turns on the main view, and with shift
static volatile u32 zoom_knob = 4;                        // the knob last turned with shift (its point is zoomed), 4: none
static volatile u32 loop_flip[2];                         // LOOP view: clicks of the blue / grey knob
static u32 loop_flip_used[2];
static volatile u32 drop_asked;                           // Drop: 1 + the layer asked, by the input function; 0 none
static volatile int drop_ticket, drop_refused;            // the ticket of the drop under way; the last refusal
static volatile u32 drop_slot, drop_layer;
static volatile u32 drop_target;                          // the layer the next Drop fills (0 / 1): a grey click switches it
static volatile u32 took_down;                            // the keys whose down the page took (bit: key - 54, bit 8: Drop)
// v0.3: what the frame function needs to log a drop and to give up on one that never ends. The input function writes
// them, the frame function reads them (single words).
static volatile u32 drop_down_at, drop_asked_at;          // frame_count when Drop went down / when the unit was asked
static volatile u32 drop_asks;                            // Drop ups that asked the unit (the frame logs each)
static volatile int drop_ask_answer;                      // the unit's answer to the last ask (a ticket, or why not)
static volatile u32 frame_now;                            // the frame count, as the input function reads it

extern "C" void illusions_shown(unsigned where, unsigned how) OP1F_NAMED("illusions_shown");
extern "C" void illusions_shown(unsigned where, unsigned how) {
    shown_where = how ? where : 8u;
    shown_how = how;
    if (!how) loop_view = 0;
}

extern "C" int illusions_input(const Op1fInput* e) OP1F_NAMED("illusions_input");
extern "C" int illusions_input(const Op1fInput* e) {
    if (e->bytes < (u32)INPUT_LEVEL_4 || !e->mine || shown_where >= (u32)SLOTS) return 0;
    if (e->what == (u32)OP1F_TURN) {
        if (e->key > 3u) return 0;
        if (!loop_view) {                                             // the knobs are the unit's, but in LOOP, EDIT and DRIVE
            if (e->key) { turns_seen = turns_seen + 1u; if (e->shift) turns_shift_seen = turns_shift_seen + 1u; }   // v0.5: for the log
            if (out_edit && !e->shift && e->key == 3u) { turned_out += e->turn; return 1; }   // v0.15: OUTPUT
            if (!e->shift || e->key == 0u) return 0;                  // and v0.4's shift page: ochre, grey, red
            turned_shift[e->key] += e->turn;
            return 1;
        }
        if (loop_view == VIEW_INPUT) {                                // INPUT: blue DRIVE, ochre (v0.5) the stereo cut's channel, grey (v0.17) AUTO PAN
            if (e->key > 3u) return 0;                                // v0.18: red, the modulation's amount
            turned[e->key] += e->turn;
            return 1;
        }
        if (e->shift) { turned_fine[e->key] += e->turn; zoom_knob = e->key; }   // shift: one frame a step, zoomed
        else turned[e->key] += e->turn;
        return 1;
    }
    const int down = e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT;
    if (e->key == (u32)KEY_DROP) {
        if (down) {
            if (drop_ticket || drop_asked) return 1;                  // one drop at a time
            drop_slot = shown_where; drop_layer = drop_target & 1u;   // v0.3: the layer the grey click chose (shift: no matter)
            drop_down_at = frame_now;
            quiet[drop_slot] = 1;                                     // fade the sound's voices before the unit writes
            took_down = took_down | 0x100u;
            return 1;
        }
        if (e->what == (u32)OP1F_UP && (took_down & 0x100u)) {
            took_down = took_down & ~0x100u;
            if (e->thread != (u32)OP1F_KEY_THREAD) { quiet[drop_slot] = 0; return 1; }
            const int t = op1f_sample_drop(&op1f_card_illusions, ASK_ENGINE, drop_slot);
            drop_ask_answer = t; drop_asked_at = frame_now; drop_asks = drop_asks + 1u;
            if (t > 0) { drop_ticket = t; drop_asked = 1u + drop_layer; drop_refused = 0; }
            else { drop_refused = t; quiet[drop_slot] = 0; }
            return 1;
        }
        return 0;
    }
    if (e->key >= (u32)CLICK_BLUE && e->key <= (u32)CLICK_RED) {
        const u32 bit = 1u << (e->key - (u32)CLICK_BLUE);
        if (e->what == (u32)OP1F_UP) { if (!(took_down & bit)) return 0; took_down = took_down & ~bit; return 1; }
        if (!down) return 0;
        const int shifted = e->shift || e->what == (u32)OP1F_DOWN_SHIFT;
        if (e->key == (u32)CLICK_RED) {                                // v0.11 (Krikor): a red click goes main -> EDIT -> LOOP -> main;
            // v0.17 (Krikor): the two swapped: shift + red click goes main -> EDIT -> LOOP -> main; a red click: in main OUTPUT /
            // LAYER MIX on the red knob (OUTPUT first), in LOOP the fades / the loop starts (in EDIT: nothing)
            if (!shifted) { if (loop_view == VIEW_LOOP) fade_edit = fade_edit ? 0u : 1u; else if (loop_view == VIEW_NONE) out_edit = out_edit ? 0u : 1u; }
            else if (loop_view == VIEW_INPUT) mod_clicks = mod_clicks + 1u;   // v0.18: INPUT: the modulation's type
            else { loop_view = loop_view == VIEW_EDIT ? VIEW_LOOP : loop_view == VIEW_LOOP ? VIEW_NONE : VIEW_EDIT; zoom_knob = 4; fade_edit = 0u; }
        }
        else if (e->key == (u32)CLICK_BLUE && loop_view == VIEW_INPUT) loop_view = VIEW_NONE;          // DRIVE: a blue click closes it
        else if (e->key == (u32)CLICK_BLUE && shifted && loop_view == VIEW_NONE) loop_view = VIEW_INPUT;   // shift + blue click: DRIVE
        else if (e->key == (u32)CLICK_GREY && shifted && loop_view == VIEW_NONE) erase_clicks = erase_clicks + 1u;   // v0.4: erase
        else if (e->key == (u32)CLICK_OCHRE && shifted && loop_view == VIEW_NONE) tune_fine = tune_fine ? 0u : 1u;   // v0.11: TUNE fine / coarse
        else if (shifted) return 0;
        else if (loop_view == VIEW_LOOP && e->key == (u32)CLICK_BLUE) loop_flip[0] = loop_flip[0] + 1u;
        else if (loop_view == VIEW_LOOP && e->key == (u32)CLICK_GREY) loop_flip[1] = loop_flip[1] + 1u;
        else if (loop_view == VIEW_NONE && e->key == (u32)CLICK_GREY) drop_target = drop_target ? 0u : 1u;   // the drop layer
        else return 0;
        took_down = took_down | bit;
        return 1;
    }
    return 0;
}

// ---------------------------------------------------------------- the frame function: layers, imports, files
static const char LOG_FILE[] = "op1f/illusions.cpp";
enum { HAVE_NONE = 0, HAVE_OWN = 1 };                    // v0.3: no SOURCE (another sound's sample) any more
struct Have { u32 kind, id, sound, dropped, done, valid; };           // what a layer's region holds now (sound, dropped, done: 0)
static Have have[SLOTS * LAYERS];
enum { JOB_NONE = 0, JOB_LOAD = 1, JOB_FEED = 3 };
static struct {
    u32 kind, slot, layer, own;                           // own: from a drop here (saved as a file, its id set)
    u32 id, off, total;                                   // load: the file's id, bytes read, its size
    const short* src; u32 frames, stereo, pos, st, out;   // import: the clip, frames done, its rate, codes
    u32 src_stereo, fold;                                 // v0.5: the clip's channels; how a stereo clip is folded
    Have to;                                              // what the region will hold
} job;
static IlImp imp[2];
static u8 codes[2][CODES_FRAME];
static short folded[FEED_FRAME];                          // v0.5: a stereo clip's chunk as one channel
static u32 seed = 0x2545f491u, frame_count;
static u32 said_memory, said_files;
static char status[48];

static void say(const char* text) { u32 i = 0; for (; text[i] && i < sizeof status - 1u; ++i) status[i] = text[i]; status[i] = 0; }
static void hex4(char* out, u32 id) { static const char D[] = "0123456789abcdef"; for (int i = 0; i < 4; ++i) out[i] = D[(id >> (12 - 4 * i)) & 15u]; }
static void file_name(char* name, u32 id) { hex4(name, id); name[4] = '.'; name[5] = 'i'; name[6] = 'l'; name[7] = 'm'; name[8] = 0; }
static void put_u32(u8* p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }
static u32 get_u32(const u8* p) { return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24); }

static void layer_off(u32 at) { lay_frames[at] = 0; }
static void layer_on(u32 at, u32 frames, u32 stereo, u32 st) {
    {   // v0.19: the layer's peak (codes from 128, 1..128) and its gain to full scale as oscillator 2's modulation, once here
        const u8* d = pool + at * (u32)REGION + (u32)HEAD; const u32 n = frames * (stereo + 1u); u32 p = 1;
        for (u32 i = 0; i < n; ++i) { const u32 c = d[i], a = c >= 128u ? c - 128u : 128u - c; if (a > p) p = a; }
        const u32 q = il_udiv(32768u, p); lay_nq[at] = q > 32767u ? 32767u : q;
    }
    lay_stereo[at] = stereo; lay_st[at] = st; lay_frames[at] = frames; imports_done = imports_done + 1u;
}

// What a layer should hold: the file of its last drop (its id, a more value), or nothing.
static int want_of(u32 slot, u32 layer, Have* w) {
    int id = 0;
    w->kind = HAVE_NONE; w->id = w->sound = w->dropped = w->done = 0; w->valid = 1;
    if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, slot, layer ? M_ID2 : M_ID1, &id) != 0) return 0;
    if (id > 0) { w->kind = HAVE_OWN; w->id = (u32)id; }
    return 1;
}
static int same(const Have* a, const Have* b) {
    return a->valid && a->kind == b->kind && a->id == b->id && a->sound == b->sound && a->dropped == b->dropped && a->done == b->done;
}

static void start_import(u32 slot, u32 layer, const short* src, u32 frames, u32 stereo, u32 own, const Have* to) {
    job.kind = JOB_FEED; job.slot = slot; job.layer = layer; job.own = own; il_copy(&job.to, to, sizeof job.to);
    job.src = src; job.frames = frames; job.pos = 0; job.out = 0;
    job.src_stereo = stereo ? 1u : 0u; job.stereo = 0;     // v0.5: every layer imported mono
    int st = 34, drive = 0, fold = FOLD_MIX;               // RATE, DRIVE and the fold as set now: for this import
    op1f_param_get(&op1f_card_illusions, ASK_ENGINE, slot, P_RATE, &st); st = (u32)rate_st((int)st);   // v0.15
    op1f_more_get(&op1f_card_illusions, ASK_ENGINE, slot, M_DRIVE, &drive);
    op1f_more_get(&op1f_card_illusions, ASK_ENGINE, slot, M_FOLD, &fold);
    job.fold = (u32)il_clamp(fold, FOLD_MIX, FOLD_R);
    job.st = (u32)il_clamp(st, 30, 99);
    il_imp_begin(&imp[0], drive, (int)job.st); il_imp_begin(&imp[1], drive, (int)job.st);
    layer_off(slot * 2u + layer);
    say("import");
}

static void finish_import(void) {
    const u32 at = job.slot * 2u + job.layer, ch = job.stereo + 1u;
    u8* r = region(job.slot, job.layer);
    const u32 frames = ch == 2u ? job.out >> 1 : job.out;
    r[0] = 'I'; r[1] = 'L'; r[2] = 'M'; r[3] = '1'; put_u32(r + 4, frames); r[8] = (u8)job.stereo; r[9] = (u8)job.st; r[10] = r[11] = 0; put_u32(r + 12, 0);
    Have h; il_copy(&h, &job.to, sizeof h);
    if (job.own) {                                        // a drop here: a new id, the layer's file, the sound told
        u32 id;
        do { seed = seed * 1664525u + 1013904223u + frame_count; id = (seed >> 16) & 0xffffu; } while (id == 0);
        char name[12]; file_name(name, id);
        const int wrote = op1f_write(&op1f_card_illusions, FOLDER, name, r, (u32)HEAD + job.out);
        if (wrote != (int)((u32)HEAD + job.out)) op1f_log(2, LOG_FILE, __LINE__, "illusions: layer %u of synth %u not kept as a file (%d)", job.layer + 1u, job.slot + 1u, wrote);
        op1f_more_set(&op1f_card_illusions, ASK_ENGINE, job.slot, job.layer ? M_ID2 : M_ID1, (int)id);
        h.kind = HAVE_OWN; h.id = id; h.sound = h.dropped = h.done = 0; h.valid = 1;
        quiet[job.slot] = 0;
    }
    il_copy(&have[at], &h, sizeof h);
    layer_on(at, frames, job.stereo, job.st);
    op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u layer %u: %u frames mono at %u us%s", job.slot + 1u, job.layer + 1u, frames, job.st,
             !job.src_stereo ? "" : job.fold == (u32)FOLD_L ? ", from a stereo cut's L" : job.fold == (u32)FOLD_R ? ", from a stereo cut's R" : ", from a stereo cut's L + R");
    job.kind = JOB_NONE;
    say("");
}

static void step_job(void) {
    if (job.kind == JOB_LOAD) {
        u8* r = region(job.slot, job.layer);
        char name[12]; file_name(name, job.id);
        const u32 room = (u32)REGION - job.off, ask = room < (u32)OP1F_READ_PART_FRAME ? room : (u32)OP1F_READ_PART_FRAME;
        const int got = op1f_read_part(&op1f_card_illusions, FOLDER, name, job.off, r + job.off, ask);
        if (got == OP1F_NOT_NOW) return;                  // the frame's allowance: next frame
        if (got > 0) { job.off += (u32)got; if ((u32)got == ask && job.off < (u32)REGION) return; }
        const u32 at = job.slot * 2u + job.layer;
        il_copy(&have[at], &job.to, sizeof job.to);       // tried: not again until the wish changes
        if (got < 0) op1f_log(2, LOG_FILE, __LINE__, "illusions: layer file %s not read (%d)", name, got);
        if (job.off >= (u32)HEAD && r[0] == 'I' && r[1] == 'L' && r[2] == 'M' && r[3] == '1') {
            const u32 frames = get_u32(r + 4), stereo = r[8] ? 1u : 0u, st = r[9];
            if (st >= 30u && st <= 99u && (u32)HEAD + frames * (stereo + 1u) <= job.off) {
                if (stereo) {                                 // v0.5: a stereo file of v0.3 / v0.4 played as mono, (L + R) / 2
                    u8* d = r + (u32)HEAD;
                    for (u32 i = 0; i < frames; ++i) d[i] = (u8)(((u32)d[2u * i] + (u32)d[2u * i + 1u] + 1u) >> 1);
                    op1f_log(3, LOG_FILE, __LINE__, "illusions: layer file %s is stereo: played as mono (L + R)", name);
                }
                layer_on(at, frames, 0u, st);
            }
        }
        job.kind = JOB_NONE; say("");
        return;
    }
    if (job.kind == JOB_FEED) {                           // FEED_FRAME clip frames a frame through the sampling path
        u8* r = region(job.slot, job.layer) + (u32)HEAD;
        // v0.5: one channel always: a mono clip as it is; a stereo clip's L, R, or (L + R) / 2
        u32 take = job.frames - job.pos; if (take > (u32)FEED_FRAME) take = (u32)FEED_FRAME;   // about 2.3 M x86 instructions a frame
        const int last = job.pos + take >= job.frames;
        const short* src = job.src + job.pos;
        int stride = 1;
        if (job.src_stereo) {
            const short* p = job.src + 2u * job.pos;
            if (job.fold == (u32)FOLD_MIX) { for (u32 i = 0; i < take; ++i) folded[i] = (short)(((int)p[2u * i] + (int)p[2u * i + 1u]) >> 1); src = folded; }
            else { src = p + (job.fold == (u32)FOLD_R ? 1 : 0); stride = 2; }
        }
        int n = il_imp_feed(&imp[0], src, stride, (int)take, codes[0]);
        if (last) n += il_imp_finish(&imp[0], codes[0] + n);
        for (int i = 0; i < n && job.out < (u32)CODES_MOST; ++i) r[job.out++] = codes[0][i];
        job.pos += take;
        if (last) finish_import();
        return;
    }
}

// v0.3: each ask logged (the layer, the unit's answer); a Drop held down for ever, or a drop the unit never finishes,
// no longer leaves the sound faded out and every later Drop ignored.
enum { DROP_GIVE_UP = 600, IL_NO_ANSWER = -1000 };       // frames (about 10 s); our own refusal: the unit never answered
static u32 drop_asks_said;
static const char* why_text(int why) {
    return why == OP1F_EMPTY ? "no tape cut on the clipboard" : why == OP1F_BUSY ? "busy" : why == OP1F_TOO_LARGE ? "too large" :
           why == OP1F_NOT_NOW ? "not now" : why == OP1F_NOT_HERE ? "not this engine's sound" : why == IL_NO_ANSWER ? "no answer" : "refused";
}
static void watch_drop_keys(void) {
    frame_now = frame_count;
    if (drop_asks != drop_asks_said) {
        drop_asks_said = drop_asks;
        const int t = drop_ask_answer;
        if (t > 0) op1f_log(3, LOG_FILE, __LINE__, "illusions: drop into synth %u layer %u asked (ticket %d)", drop_slot + 1u, drop_layer + 1u, t);
        else op1f_log(2, LOG_FILE, __LINE__, "illusions: drop into synth %u layer %u not taken by the unit: %s (%d)", drop_slot + 1u, drop_layer + 1u, why_text(t), t);
    }
    if ((took_down & 0x100u) && !drop_ticket && quiet[drop_slot] && frame_count - drop_down_at > (u32)DROP_GIVE_UP) {
        quiet[drop_slot] = 0;
        op1f_log(2, LOG_FILE, __LINE__, "illusions: Drop held %u frames without its up: synth %u plays again", (u32)DROP_GIVE_UP, drop_slot + 1u);
    }
    if (drop_ticket && frame_count - drop_asked_at > (u32)DROP_GIVE_UP) {
        op1f_log(2, LOG_FILE, __LINE__, "illusions: the unit did not finish drop %d into synth %u in %u frames: given up", drop_ticket, drop_slot + 1u, (u32)DROP_GIVE_UP);
        quiet[drop_slot] = 0; drop_refused = IL_NO_ANSWER; drop_ticket = 0; drop_asked = 0;
    }
}

// Drops: the unit puts the clip into this sound's sample; then it is imported into the asked layer.
static void watch_drop(void) {
    if (!drop_ticket) return;
    Op1fSample got; got.bytes = 0;
    if (op1f_sample_get(&op1f_card_illusions, drop_slot, &got) != 0 || got.bytes < (u32)SAMPLE_BYTES || (int)got.done != drop_ticket) return;
    const u32 slot = drop_slot, layer = drop_layer;
    drop_ticket = 0; drop_asked = 0;
    if (got.answer <= 0 || got.data == 0) {
        drop_refused = got.answer < 0 ? got.answer : OP1F_EMPTY; quiet[slot] = 0;
        op1f_log(2, LOG_FILE, __LINE__, "illusions: drop into synth %u layer %u refused when the unit did it: %s (%d)", slot + 1u, layer + 1u, why_text(drop_refused), (int)got.answer);
        return;
    }
    if (job.kind != JOB_NONE) { have[job.slot * 2u + job.layer].valid = 0; job.kind = JOB_NONE; }   // the drop goes first
    Have to; to.kind = HAVE_OWN; to.id = 0; to.sound = to.dropped = to.done = 0; to.valid = 1;
    start_import(slot, layer, got.data, (u32)got.answer, got.stereo, 1, &to);
}

// One wish a frame is looked at and, when it differs from what the region holds, a job started (the shown sound first).
static void look_for_work(u32 riding) {
    if (job.kind != JOB_NONE || drop_ticket) return;
    const u32 first = shown_where < (u32)SLOTS ? shown_where : 0u;
    for (u32 n = 0; n < (u32)SLOTS; ++n) {
        const u32 slot = (first + n) & 7u;
        if (!(riding & (1u << slot)) || quiet[slot]) continue;
        for (u32 layer = 0; layer < (u32)LAYERS; ++layer) {
            Have w;
            if (!want_of(slot, layer, &w)) continue;
            const u32 at = slot * 2u + layer;
            if (same(&have[at], &w)) continue;
            if (w.kind == HAVE_NONE) { layer_off(at); il_copy(&have[at], &w, sizeof w); continue; }
            job.kind = JOB_LOAD; job.slot = slot; job.layer = layer; job.id = w.id; job.off = 0; il_copy(&job.to, &w, sizeof w);
            layer_off(at); say("loading a layer");
            return;
        }
    }
}

// ---------------------------------------------------------------- the page
static const unsigned KNOB_COLOUR[4] = {OP1F_COLOUR(0x3c, 0x60, 0x87), OP1F_COLOUR(0x8a, 0x65, 0x3c), OP1F_COLOUR(0xa2, 0xa4, 0xa6), OP1F_COLOUR(0xe5, 0x28, 0x17)};
static const unsigned GREY = OP1F_COLOUR(0xa2, 0xa4, 0xa6), DARK = OP1F_COLOUR(0x37, 0x3d, 0x42), WHITE = OP1F_COLOUR(0xff, 0xff, 0xff);
static const unsigned WAVE = OP1F_COLOUR(0x7f, 0xb8, 0xd8), LOOPC = OP1F_COLOUR(0x2c, 0x55, 0x78);   // v0.9: the loop's span lighter (was 26 40 56: hardly seen on the dark box)
static const unsigned WAVE_OFF = OP1F_COLOUR(0x5a, 0x62, 0x68);   // v0.4: the wave before start and after end
// v0.16 (Krikor, after his test.png): panes of 66 rows (y 2-67, 71-136; layer 1 alone 2-136), "2 drop here" under it at
// y 141; values in a band y 160-180 at the biggest size (3, 2 or 1 times the font) at which all four fit their columns,
// names at y 188; the columns spread to the sides of the building (box x 152-327)
enum { WAVE_X = 16, WAVE_W = 448, WAVE_H = 66, WAVE1_Y = 2, WAVE2_Y = 71, VALUE_Y = 160, NAME_Y = 188, VALUE_W_MOST = 72 };
enum { WAVE_TALL = 135, STRIP2_Y = 141 };                  // v0.10: layer 1 alone (layer 2 has no sample of its own); "2 drop here" flat under it
static const int MIDDLES[4] = {38, 113, 367, 442};        // v0.16: spread to the sides (the building in the middle)
static u8 view_lo[2][WAVE_W], view_hi[2][WAVE_W];        // the shown sound's layers, a column each
static u32 view_key[2], view_done[2];                      // what the columns were made from; how many are made

// v0.14: a page that holds its picture (base 33; v0.16: skin H gone, the freespace page). Every frame the page is worked out twice: once to know what it would paint (each part's
// painting reduced to a check word and the rectangle it covers, nothing painted), once to paint only the parts that
// changed since the picture in hand was painted (the display has two pictures; each keeps its own record). Where a
// part was or is, the scene is put back first (the background, the screens, the moving people, the glow, the crystal,
// composed in a strip of memory and laid down with op1f_paint_block), then the part is painted again. The waves,
// markers, values and texts are v0.13's own drawing.
enum { IT_PANE0 = 0, IT_TEXT0, IT_PANE1, IT_TEXT1, IT_VALUE, IT_NAME = IT_VALUE + 4, IT_HELP = IT_NAME + 4, IT_STATUS, IT_COUNT };
enum { HELP_Y = 215 };                                     // v0.14 (Krikor): the help line on a dark band at the bottom
struct PgRec { u32 hash; int x0, y0, x1, y1; };            // a part: its check word and the rectangle it covers (x1, y1 past)
static PgRec pg_now[IT_COUNT];
static u32 pg_mode, pg_paint, pg_item, pg_outline = 1, pg_quiet, pg_boxed;   // pg_mode 0: work out only; 1: paint the parts in pg_paint
                                                           // pg_quiet: a pane's drawing, whose check word is its inputs'
static int pane_n, pane_x[2], pane_y[2], pane_w[2], pane_h[2];   // the panes shown (the scene darkened behind them)
static const unsigned EDGE = OP1F_COLOUR(0x10, 0x10, 0x10);
static void pg_take(int x, int y, int w, int h, u32 a, u32 b) {
    if (pg_quiet) return;
    PgRec* r = &pg_now[pg_item];
    u32 k = r->hash; k = (k ^ (u32)x) * 16777619u; k = (k ^ (u32)y) * 16777619u; k = (k ^ (u32)w) * 16777619u;
    k = (k ^ (u32)h) * 16777619u; k = (k ^ a) * 16777619u; k = (k ^ b) * 16777619u; r->hash = k;
    if (w <= 0 || h <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > 480) w = 480 - x;
    if (y + h > 224) h = 224 - y;
    if (w <= 0 || h <= 0) return;
    if (r->x1 <= r->x0) { r->x0 = x; r->y0 = y; r->x1 = x + w; r->y1 = y + h; return; }
    if (x < r->x0) r->x0 = x;
    if (y < r->y0) r->y0 = y;
    if (x + w > r->x1) r->x1 = x + w;
    if (y + h > r->y1) r->y1 = y + h;
}
static void item(u32 i) { pg_item = i; }
static int pg_on() { return pg_mode && ((pg_paint >> pg_item) & 1u); }
// v0.14 (Krikor): the panes drawn as the Illusions plugin draws its WaveView, in its greys: a white slab with an ink
// outline and a hard ink shadow, a dotted centre line, the wave as a light mass outlined in ink and hatched with
// diagonal lines rising to the right. A pane is drawn into a buffer of its own (v0.13's drawing, its colours mapped),
// finished there (outline, hatching) and laid down in one block.
static const unsigned INK = OP1F_COLOUR(0x16, 0x16, 0x16), SLAB = OP1F_COLOUR(180, 181, 183), CONCRETE = OP1F_COLOUR(200, 196, 220), MASS_INK = OP1F_COLOUR(104, 100, 128);   // v0.19 (Krikor, C3): a grey slab, the wave in the building's tones
static const unsigned OFF_FILL = OP1F_COLOUR(190, 188, 202), OFF_INK = OP1F_COLOUR(142, 140, 156), HOT_FILL = OP1F_COLOUR(0xe5, 0x28, 0x17);   // v0.16 (Krikor): past full scale in the red knob's red
static const unsigned SHADE = OP1F_COLOUR(0xd8, 0xd9, 0xdc), DIM_INK = OP1F_COLOUR(0x8c, 0x8c, 0x8c);
// v0.16: the buffer holds 68 rows (a pane of the two-pane layout); layer 1's tall pane (135 rows) is drawn in two bands,
// its drawing run once a band (each column's mass is kept whole, so the outline and hatching meet across the seam)
enum { PANE_ROWS = 68, PANE_MOST = 448 * PANE_ROWS };
static unsigned short pane_buf[PANE_MOST];                  // also the scene's strip (compose): never both at once
static int pn_on, pn_x, pn_y, pn_w, pn_h;                 // the band being drawn (v0.16)
static int pf_y, pf_h, pane_band;                        // v0.16: the whole pane's rows; the band's first row in it
struct PnText { int x, y; char t[40]; unsigned c; };    // v0.16: the sample info is one text of up to 39 characters
static PnText pn_text[6]; static int pn_texts;
static unsigned pane_colour(unsigned c);                  // v0.13's colours on the slab (below the page's colours)
static void pane_mark(int x, int y, int h, unsigned m);
static void pane_fill(int x, int y, int w, int h, unsigned colour) {
    unsigned m = pane_colour(colour);
    if (m >= 5u && m <= 7u) {                              // the wave's mass (T_MASS..T_HOT): its columns kept for pane_end
        const int y0 = y < pf_y ? pf_y : y, y1 = y + h > pf_y + pf_h ? pf_y + pf_h : y + h;   // v0.16: the whole column
        if (w == 1) pane_mark(x, y0, y1 - y0, m - 5u);
        else m = m == 5u ? CONCRETE : m == 6u ? OFF_FILL : HOT_FILL;   // (none so wide: plain)
    }
    const unsigned short c = (unsigned short)m;
    if (x < pn_x) { w -= pn_x - x; x = pn_x; }
    if (y < pn_y) { h -= pn_y - y; y = pn_y; }
    if (x + w > pn_x + pn_w) w = pn_x + pn_w - x;
    if (y + h > pn_y + pn_h) h = pn_y + pn_h - y;
    for (int r = 0; r < h; ++r) { unsigned short* d = pane_buf + (y - pn_y + r) * pn_w + (x - pn_x); for (int k = 0; k < w; ++k) d[k] = c; }
}
static void pbox(void* canvas, int x, int y, int w, int h, unsigned colour) {
    pg_take(x, y, w, h, colour, 0x426f78u);
    if (!pg_on() || w <= 0 || h <= 0) return;
    if (pn_on) pane_fill(x, y, w, h, colour);
    else op1f_paint_box(canvas, x, y, w, h, colour);
}
static void pmark(int x, int y, int w, int h) { pg_take(x, y, w, h, 0, 0x6d61726bu); }   // a pane: the scene darkened, nothing painted
static int in_pane(int x, int y, int w, int h) {
    for (int i = 0; i < pane_n; ++i)
        if (x >= pane_x[i] && y >= pane_y[i] && x + w <= pane_x[i] + pane_w[i] && y + h <= pane_y[i] + pane_h[i]) return 1;
    return 0;
}
// a text; off the panes (and unless pg_outline is 0) with a dark edge of one pixel, so that it reads over the scene
static int ptext(void* canvas, int x, int y, const char* text, unsigned colour, int scale) {
    u32 n = 0, k = 0x54u;
    while (text[n] && n < 128u) { k = (k ^ (u32)(unsigned char)text[n]) * 16777619u; ++n; }
    const int w = ((int)n * 6 - 1) * scale, h = 7 * scale;
    if (!n) return 0;
    if (pg_boxed && !in_pane(x, y, w, h)) {               // under a pane: on a dark box (an edge would meet the shadow
        pg_take(x - 1, y - 1, w + 2, h + 1, colour ^ k, (u32)scale | 0x200u);   // or the next pane)
        if (pg_on()) { op1f_paint_box(canvas, x - 1, y - 1, w + 2, h + 1, EDGE); op1f_paint_text(canvas, x, y, text, colour, scale); }
        return w;
    }
    const int edge = pg_outline && !in_pane(x, y, w, h);
    if (edge) pg_take(x - 1, y - 1, w + 2, h + 2, colour ^ k, (u32)scale | 0x100u);
    else pg_take(x, y, w, h, colour ^ k, (u32)scale);
    if (pg_on() && pn_on) {                                // in a pane: painted once the pane is laid down
        if (pn_texts < 6) { PnText* q = &pn_text[pn_texts++]; q->x = x; q->y = y; q->c = colour == GREY ? DIM_INK : colour; u32 i = 0; for (; i < n && i < 39u; ++i) q->t[i] = text[i]; q->t[i] = 0; }
        return w;
    }
    if (pg_on()) {
        if (edge) {
            op1f_paint_text(canvas, x - 1, y, text, EDGE, scale); op1f_paint_text(canvas, x + 1, y, text, EDGE, scale);
            op1f_paint_text(canvas, x, y - 1, text, EDGE, scale); op1f_paint_text(canvas, x, y + 1, text, EDGE, scale);
        }
        op1f_paint_text(canvas, x, y, text, colour, scale);
    }
    return w;
}
static inline u32 sig_mix(u32 k, u32 v) { return (k ^ v) * 16777619u; }
// what a pane's wave, markers and zoom are drawn from (working them out costs as much as drawing them): its check word
static u32 pane_sig(u32 slot, u32 layer, int y0, int h, const int* m, u32 zoomed) {
    const u32 at = slot * 2u + layer;
    u32 k = sig_mix(2166136261u, slot * 8u + layer); k = sig_mix(k, (u32)y0); k = sig_mix(k, (u32)h); k = sig_mix(k, zoomed);
    k = sig_mix(k, lay_frames[at]); k = sig_mix(k, lay_st[at]); k = sig_mix(k, lay_stereo[at]); k = sig_mix(k, imports_done);
    k = sig_mix(k, view_key[layer]); k = sig_mix(k, view_done[layer]); k = sig_mix(k, (u32)loop_view);
    for (u32 f = 0; f < (u32)PER_LAYER; ++f) k = sig_mix(k, (u32)m[mi(layer, f)]);   // only this layer's values
    for (u32 f = 0; f < (u32)PER_LAYER_V4; ++f) k = sig_mix(k, (u32)m[vi(layer, f)]);
    k = sig_mix(k, (u32)m[M_FADE + layer]);
    return k;
}
struct PgQuiet { PgQuiet() { pg_quiet = 1; } ~PgQuiet() { pg_quiet = 0; } };

// No division by the compiler anywhere in the pack: the unit's loader links no __divsi3 / __udivsi3 (v0.1 asked for
// them and was skipped). a / 10 by il_udiv, which is written out.
static u32 div10(u32 a) { return il_udiv(a, 10u); }
static u32 put_int(char* out, int n) {
    u32 at = 0;
    if (n < 0) { out[at++] = '-'; n = -n; }
    char d[12]; u32 k = 0; u32 u = (u32)n;
    do { const u32 t = div10(u); d[k++] = (char)('0' + (u - 10u * t)); u = t; } while (u && k < 11u);
    while (k) out[at++] = d[--k];
    out[at] = 0;
    return at;
}
static void centred(void* canvas, int middle, int y, const char* text, unsigned colour, int scale) {
    int n = 0; while (text[n]) ++n;
    ptext(canvas, middle - (((6 * n - 1) * scale) >> 1), y, text, colour, scale);
}
// v0.16: a value or a name in column k, kept on the screen and off the building's box
static void centred_on(void* canvas, u32 k, int y, const char* text, unsigned colour, int scale) {
    int n = 0; while (text[n]) ++n;
    const int w = (6 * n - 1) * scale, lo = k == 2u ? FS_X + FS_W + 1 : 2, hi = k == 1u ? FS_X - 1 : 478;
    int x = MIDDLES[k] - (w >> 1);
    if (x + w > hi) x = hi - w;
    if (x < lo) x = lo;
    ptext(canvas, x, y, text, colour, scale);
}
// v0.16 (Krikor): a layer's label upright in the left margin, read from bottom to top, its last row at ybot - 1; the
// base's 5x7 font (FS_FONT, the base's own glyphs), laid down as one block (pixels of the key left out)
static unsigned short up_buf[7 * 6 * 16];
static void ptext_up(void* canvas, int x, int ybot, const char* text, unsigned colour) {
    u32 n = 0, k = 0x5570u;
    while (text[n] && n < 16u) { k = (k ^ (u32)(unsigned char)text[n]) * 16777619u; ++n; }
    if (!n) return;
    const int len = 6 * (int)n - 1;
    pg_take(x, ybot - len, 7, len, colour ^ k, 0x7570u);
    if (!pg_on()) return;
    const unsigned short key = (unsigned short)(colour ^ 0xffffu);
    for (int i = 0; i < 7 * len; ++i) up_buf[i] = key;
    for (u32 i = 0; i < n; ++i) {
        u32 c = (unsigned char)text[i]; if (c < 32u || c > 126u) c = 63u;
        const unsigned char* g = FS_FONT + (c - 32u) * 7u;
        for (int r = 0; r < 7; ++r)
            for (int b = 0; b < 5; ++b)
                if (g[r] & (0x10 >> b)) { const int X = (int)i * 6 + b; up_buf[(len - 1 - X) * 7 + r] = (unsigned short)colour; }
    }
    op1f_paint_block(canvas, x, ybot - len, 7, len, up_buf, 7, key);
}
static void rate_text(char* out, int st) {               // 1e6 / st Hz as "29.4k"
    const u32 tenths = il_udiv(10000u + (u32)st / 2u, (u32)il_clamp(st, 30, 99));   // kHz x 10, rounded
    const u32 whole = div10(tenths);
    u32 at = put_int(out, (int)whole);
    out[at++] = '.'; out[at++] = (char)('0' + (tenths - 10u * whole)); out[at++] = 'k'; out[at] = 0;
}

// The columns of a layer's picture, a part a frame (a column: the lowest and highest code of its span).
static void make_view(u32 slot, u32 layer) {
    const u32 at = slot * 2u + layer, frames = lay_frames[at], ch = lay_stereo[at] + 1u;
    const u32 key = frames ? (slot << 28) ^ (layer << 27) ^ frames ^ (lay_st[at] << 20) : 0u;
    if (key != view_key[layer]) { view_key[layer] = key; view_done[layer] = 0; }
    if (!frames || !pool || view_done[layer] >= (u32)WAVE_W) return;
    const u8* d = region(slot, layer) + (u32)HEAD;
    u32 budget = 60000;
    while (view_done[layer] < (u32)WAVE_W && budget) {
        const u32 x = view_done[layer];
        const u32 a = il_udiv(x * frames, (u32)WAVE_W);
        u32 b = il_udiv((x + 1u) * frames, (u32)WAVE_W);
        if (b <= a) b = a + 1u;
        if (b > frames) b = frames;
        u8 lo = 255, hi = 0;
        for (u32 i = a; i < b; ++i) { const u8 c = d[i * ch]; if (c < lo) lo = c; if (c > hi) hi = c; }
        if (lo > hi) lo = hi = 128;
        view_lo[layer][x] = lo; view_hi[layer][x] = hi;
        budget = budget > (b - a) + 1u ? budget - ((b - a) + 1u) : 0u;
        view_done[layer] = x + 1u;
    }
}

static int x_of(u32 p, u32 frames) { return WAVE_X + (int)il_udiv(p * (u32)WAVE_W, frames); }
// v0.16 (Krikor): a position as a time ("850ms", "1.18s", "12.4s"), or in samples (frames) while shift is held (the fine
// steps: a frame each) and in the zoom; no longer the Mirage's page.frame
static void time_text(char* t, u32 us) {
    u32 n = 0;
    if (us < 999500u) { n = put_int(t, (int)il_udiv(us + 500u, 1000u)); t[n++] = 'm'; t[n++] = 's'; t[n] = 0; return; }
    if (us < 9995000u) { const u32 cs = il_udiv(us + 5000u, 10000u), w = il_udiv(cs, 100u); n = put_int(t, (int)w); t[n++] = '.';
        const u32 r = cs - 100u * w, d = div10(r); t[n++] = (char)('0' + d); t[n++] = (char)('0' + (r - 10u * d)); t[n++] = 's'; t[n] = 0; return; }
    const u32 ds = il_udiv(us + 50000u, 100000u), w = div10(ds); n = put_int(t, (int)w); t[n++] = '.'; t[n++] = (char)('0' + (ds - 10u * w)); t[n++] = 's'; t[n] = 0;
}
static void pos_text(char* t, u32 p) { put_int(t, (int)p); }   // in samples (the zoom)
// a LOOP / EDIT value: the point held to the layer (an end: the frame after the last played, so the end of a whole
// layer reads as its length); a layer 2 without its sample takes layer 1's frames and rate
static void pos_value(char* t, u32 where, u32 layer, u32 field, const int* m, u32 samples) {
    const u32 at = where * 2u + layer, from = lay_frames[at] ? at : where * 2u, frames = lay_frames[from];
    u32 p = pos_of(m, layer, field);
    if (frames && p > frames - 1u) p = frames - 1u;
    if (field == (u32)F_END || field == (u32)F_LEND) p += 1u;
    if (samples || !frames) { put_int(t, (int)p); return; }
    time_text(t, p * lay_st[from]);
}
// v0.4: the shift page's values as text
static void vol_text(char* t, int v) {                    // "-inf", "0db", "+6db", "-12db"
    if (v <= 0) { t[0] = '-'; t[1] = 'i'; t[2] = 'n'; t[3] = 'f'; t[4] = 0; return; }
    const int db = il_clamp(v, 1, 73) - 49; u32 n = 0;
    if (db > 0) t[n++] = '+';
    n += put_int(t + n, db); t[n++] = 'd'; t[n++] = 'b'; t[n] = 0;
}
static void tune_text(char* t, int cents) {               // "0st", "+2st -50c": the semitones and cents render uses
    const int x = il_clamp(cents, -1200, 1200) + 1250, s = ((x * 5243) >> 19) - 12, c = x - 100 * (s + 12) - 50;
    u32 n = 0;
    if (s > 0) t[n++] = '+';
    n += put_int(t + n, s); t[n++] = 's'; t[n++] = 't';
    if (c) { t[n++] = ' '; if (c > 0) t[n++] = '+'; n += put_int(t + n, c); t[n++] = 'c'; }
    t[n] = 0;
}
static const char MODE_NAME[N_MODES][8] = {"fwd", "bwd", "fbwd"};   // v0.10; v0.19 (Krikor): "fbwd" (was "fwdbwd")

// v0.9: the wave at the layer's VOLUME (Krikor: show the boost): each code through il_lvl as render takes it (a cut
// smaller, a boost bigger with its soft knee); where it goes past full scale (it drives the filter harder) the column
// is drawn in a pale amber (HOT), held to the box. Full scale is the box's half height.
// v0.10 (Krikor): the markers in the colours of the knobs that move them, in every view: layer 1's start blue, end ochre;
// layer 2's start grey, end red; the loop's start and end in lighter tones of the same, dotted, always shown (also with
// the loop off, and on the main view); the loop's span filled when it is on (v0.12: the crossfade shaded as its ramp). Layer 2 without
// a sample of its own: a thin line with its number (and "drop here" when it is the drop layer), layer 1 taller.
static const unsigned HOT = OP1F_COLOUR(0xf2, 0xc4, 0x6d);       // not the ochre knob's colour: layer 1's end marker is
static const unsigned FADEC = OP1F_COLOUR(0x5f, 0x93, 0xbd);     // v0.12: the crossfade's shading, under its ramp
static const unsigned LIGHT[4] = {OP1F_COLOUR(0x9d, 0xb0, 0xc3), OP1F_COLOUR(0xc5, 0xb2, 0x9d), OP1F_COLOUR(0xd0, 0xd1, 0xd2), OP1F_COLOUR(0xf2, 0x93, 0x8b)};
// While a pane is drawn, its mass is kept as marks (1..7, no colour of the page's), coloured when it is laid down:
// 1 / 2 its outline / hatching, 3 / 4 the same outside start..end, 5 the mass, 6 outside start..end, 7 past full scale
enum { T_EDGE = 1, T_HATCH = 2, T_EDGE_OFF = 3, T_HATCH_OFF = 4, T_MASS = 5, T_MASS_OFF = 6, T_HOT = 7 };
static const unsigned INFO_BACK = OP1F_COLOUR(226, 228, 226), INFO_INK = OP1F_COLOUR(60, 64, 68);   // v0.16: the sample info's backing and text
// v0.16 (Krikor): the loop's span in the building's face colour (150,146,172) at 60 % over the slab's white; the crossfade's
// zone in a light ochre (Krikor chose it, "more readable", over the same face colour at 30 %: 224,223,231)
static const unsigned LOOP_FILL = OP1F_COLOUR(146, 144, 158);   // v0.19 (Krikor): the face at 60 % over the grey slab, then 10 % darker
static const unsigned FADE_FILL = OP1F_COLOUR(232, 200, 150);
static const unsigned LABEL = OP1F_COLOUR(0xff, 0xff, 0xf0);   // a box of the slab's white over the wave (the white of v0.13's lines turns to ink)
static unsigned pane_colour(unsigned c) {
    return c == LABEL ? SLAB : c == WAVE ? T_MASS : c == WAVE_OFF ? T_MASS_OFF : c == HOT ? T_HOT : c == LOOPC ? LOOP_FILL : c == FADEC ? FADE_FILL : c == WHITE || c == DARK ? INK : c;
}
static inline int pane_mass(unsigned short p) { return (unsigned)(p - 1u) < 7u; }
// the wave's columns as drawn (a mass of one column each): its outline and hatching are worked out from them
static short col_t[448], col_b[448];
static unsigned char col_m[448];
static unsigned char mod3[480 + 224];
static void pane_mark(int x, int y, int h, unsigned m) {   // a column of mass, from pane_fill
    const int c = x - pn_x;
    if (c < 0 || c >= pn_w || h <= 0) return;
    if (col_t[c] > col_b[c]) { col_t[c] = (short)y; col_b[c] = (short)(y + h); col_m[c] = (unsigned char)m; return; }
    if (y < col_t[c]) col_t[c] = (short)y;
    if (y + h > col_b[c]) col_b[c] = (short)(y + h);
}
static void pane_begin(int x, int y, int w, int h) {      // the slab and its dotted centre line
    pf_y = y; pf_h = h; y += pane_band; h = pf_h - pane_band < (int)PANE_ROWS ? pf_h - pane_band : (int)PANE_ROWS;   // v0.16: this band
    pn_on = 1; pn_x = x; pn_y = y; pn_w = w; pn_h = h; pn_texts = 0;
    if (!mod3[1]) { u32 q = 0; for (u32 i = 0; i < sizeof mod3; ++i) { mod3[i] = (unsigned char)q; if (++q == 3u) q = 0; } }
    for (int c = 0; c < w; ++c) { col_t[c] = 1; col_b[c] = 0; }
    for (int i = 0; i < w * h; ++i) pane_buf[i] = (unsigned short)SLAB;
    const int mid = pf_y + (pf_h >> 1) - pn_y;
    if (mid >= 0 && mid < h) { unsigned short* m = pane_buf + mid * w; for (int k = 2; k < w - 2; k += 3) m[k] = (unsigned short)INK; }
}
static void pane_end(void* canvas) {                       // the mass outlined and hatched, laid down; outline, shadow, texts
    const int w = pn_w, h = pn_h;
    static const unsigned short FILL[3] = {(unsigned short)CONCRETE, (unsigned short)OFF_FILL, (unsigned short)HOT_FILL};
    for (int c = 0; c < w; ++c) {                          // each column of the mass: outline where its neighbours do not
        const int t = col_t[c], b = col_b[c];              // reach, hatching inside on (x + y) a multiple of 3
        if (t >= b) continue;
        const unsigned m = col_m[c], ink = m == 1u ? OFF_INK : MASS_INK, fill = FILL[m];   // v0.19: the mass's own ink
        int et = t + 1, eb = b - 1;
        for (int s = -1; s <= 1; s += 2) {
            const int n = c + s;
            if (n < 0 || n >= w || col_t[n] >= col_b[n]) { et = b; eb = b; break; }
            if (col_t[n] > et) et = col_t[n];
            if (col_b[n] < eb) eb = col_b[n];
        }
        if (et > b) et = b;
        if (eb < et) eb = et;
        const int ya = t > pn_y ? t : pn_y, yb = b < pn_y + h ? b : pn_y + h;   // v0.16: this band's rows of it
        unsigned short* d = pane_buf + (ya - pn_y) * w + c;
        int y = ya, k = mod3[pn_x + c + ya];               // (x + y) mod 3 as y goes down
        for (; y < yb; ++y, d += w) {
            const unsigned p = *d;
            if (p >= 8u) { if (++k == 3) k = 0; continue; }   // drawn over (a marker, a ramp)
            *d = (unsigned short)(y < et || y >= eb || k == 0 ? ink : fill);
            if (++k == 3) k = 0;
        }
    }
    pn_on = 0;
    op1f_paint_block(canvas, pn_x, pn_y, w, h, pane_buf, w, -1);
    if (pane_band + h < pf_h) return;                       // v0.16: a band above the last: its texts and the edges with the last
    op1f_paint_box(canvas, pn_x, pf_y, w, 1, INK); op1f_paint_box(canvas, pn_x, pf_y + pf_h - 1, w, 1, INK);
    op1f_paint_box(canvas, pn_x, pf_y, 1, pf_h, INK); op1f_paint_box(canvas, pn_x + w - 1, pf_y, 1, pf_h, INK);
    op1f_paint_box(canvas, pn_x + 2, pf_y + pf_h, w, 2, INK); op1f_paint_box(canvas, pn_x + w, pf_y + 2, 2, pf_h, INK);
    for (int i = 0; i < pn_texts; ++i) op1f_paint_text(canvas, pn_text[i].x, pn_text[i].y, pn_text[i].t, pn_text[i].c, 1);
}
struct PaneDraw { void* c; PaneDraw(void* canvas, int x, int y, int w, int h) : c(canvas) { pane_begin(x, y, w, h); } ~PaneDraw() { pane_end(c); } };
static int wave_y(int mid, int half, u32 code, int g, u32* hot) {   // the screen row of an 8-bit code at the level g
    const int y14 = il_lvl(((int)code - 128) << 7, g);
    if (y14 > 16384 || y14 < -16384) *hot = 1;
    return mid - il_clamp((y14 * half) >> 14, -half, half);
}
static void tick(void* canvas, int x, int y0, int h, unsigned colour, int dotted) {   // a marker: 2 columns with a dark edge, solid or dotted
    if (x > WAVE_X) pbox(canvas, x - 1, y0, 1, h, DARK);
    if (x + 2 < WAVE_X + WAVE_W) pbox(canvas, x + 2, y0, 1, h, DARK);
    if (!dotted) { pbox(canvas, x, y0, 2, h, colour); return; }
    for (int y = 0; y < h; y += 6) pbox(canvas, x, y0 + y, 2, h - y < 3 ? h - y : 3, colour);
}
// v0.11: a ramp line across [x0, x1): up (fade in, rising = 1) or down (fade out); v0.12: one pixel, over its shading
static void ramp(void* canvas, int x0, int x1, int y0, int h, int rising, unsigned colour) {
    const int w = x1 - x0; if (w <= 0) return;
    for (int x = 0; x < w; ++x) {
        const int f = (int)il_udiv((u32)(x * (h - 2)), (u32)w);
        pbox(canvas, x0 + x, rising ? y0 + h - 2 - f : y0 + f, 1, 1, colour);   // v0.12: a thin line, nothing filled
    }
}
// v0.12 (Krikor): the crossfade's zone shaded in the shape of its ramp: each column filled from the ramp down to the
// box's bottom (the level of that part of the mix), behind the wave; the ramp line drawn over it
static void ramp_shade(void* canvas, int x0, int x1, int y0, int h, int rising) {
    const int w = x1 - x0; if (w <= 0) return;
    for (int x = 0; x < w; ++x) {
        const int f = (int)il_udiv((u32)(x * (h - 2)), (u32)w), y = rising ? y0 + h - 2 - f : y0 + f;
        pbox(canvas, x0 + x, y, 1, y0 + h - y, FADEC);
    }
}
static void paint_wave(void* canvas, u32 slot, u32 layer, int y0, int h, const int* m, u32 zoomed, const char* info_text, u32 info_n);
static void paint_layer(void* canvas, u32 slot, u32 layer, int y0, int h, const int* m, u32 zoomed) {
    const u32 at = slot * 2u + layer, frames = lay_frames[at];
    item(IT_PANE0 + 2u * layer);                         // v0.14: the pane, its wave and markers; its texts apart
    pmark(WAVE_X, y0, WAVE_W, h);                        // the scene darkened (v0.13: a dark box)
    item(IT_TEXT0 + 2u * layer);
    char t[40];
    const int target = (drop_target & 1u) == layer;          // v0.16: the layer the next Drop fills: "1 drop here" upright, white;
    {                                                        // the other its number alone, grey
        static const char L1[] = "1 drop here", L2[] = "2 drop here";
        const char* s = layer ? L2 : L1; u32 i = 0;
        for (; s[i] && (target || i < 1u); ++i) t[i] = s[i];
        t[i] = 0;
        // v0.16: the other layer's number at the end of its pane away from the drop layer's label (layer 1's at its top,
        // layer 2's at its bottom), so that the two labels never read as one
        ptext_up(canvas, 4, target || layer ? y0 + h - 2 : y0 + 6, t, target ? WHITE : GREY);
    }
    if (!frames) {
        item(IT_PANE0 + 2u * layer);                         // v0.14: the empty slab
        pbox(canvas, WAVE_X, y0, WAVE_W, h, SLAB);
        pbox(canvas, WAVE_X, y0, WAVE_W, 1, INK); pbox(canvas, WAVE_X, y0 + h - 1, WAVE_W, 1, INK); pbox(canvas, WAVE_X, y0, 1, h, INK); pbox(canvas, WAVE_X + WAVE_W - 1, y0, 1, h, INK);
        pbox(canvas, WAVE_X + 2, y0 + h, WAVE_W, 2, INK); pbox(canvas, WAVE_X + WAVE_W, y0 + 2, 2, h, INK);
        centred(canvas, WAVE_X + WAVE_W / 2, y0 + h / 2 - 3, layer ? "plays layer 1" : "empty", DIM_INK, 1);
        return;
    }
    // v0.16 (Krikor): no length or channels; the rate, after the layer's VOLUME, TUNE and PLAY MODE when not at their
    // starts ("+3db +2st 25.0k"), inside the pane's top-right corner on a light backing (drawn with the pane, over it)
    u32 info_n = 0;
    {
        const int vol = il_clamp(m[vi(layer, V_VOL)], 0, 73), cents = il_clamp(m[vi(layer, V_TUNE)], -1200, 1200), mode = mode_index(m[vi(layer, V_MODE)]);
        char u[16];
        if (vol != 49) { vol_text(u, vol); for (u32 k = 0; u[k]; ++k) t[info_n++] = u[k]; t[info_n++] = ' '; }
        if (cents) { tune_text(u, cents); for (u32 k = 0; u[k]; ++k) t[info_n++] = u[k]; t[info_n++] = ' '; }
        if (mode) { const char* mn = MODE_NAME[mode]; for (u32 k = 0; mn[k]; ++k) t[info_n++] = mn[k]; t[info_n++] = ' '; }
        rate_text(u, (int)lay_st[at]); for (u32 k = 0; u[k]; ++k) t[info_n++] = u[k];
        t[info_n] = 0;
    }
    item(IT_PANE0 + 2u * layer);                         // v0.14: the pane checked by its inputs, drawn only when asked
    pg_take(WAVE_X, y0, WAVE_W, h, pane_sig(slot, layer, y0, h, m, zoomed), 0x70616e65u);
    pg_take(WAVE_X + 2, y0 + h, WAVE_W, 2, 0, 0x73686164u); pg_take(WAVE_X + WAVE_W, y0 + 2, 2, h, 0, 0x73686164u);   // its shadow
    if (!pg_on()) return;
    PgQuiet quiet_;
    for (pane_band = 0; pane_band < h; pane_band += (int)PANE_ROWS) paint_wave(canvas, slot, layer, y0, h, m, zoomed, t, info_n);   // v0.16: in bands
    pane_band = 0;
}
// v0.16: the pane's wave, markers and info, drawn into the band pane_band of the pane (see PANE_ROWS)
static void paint_wave(void* canvas, u32 slot, u32 layer, int y0, int h, const int* m, u32 zoomed, const char* info_text, u32 info_n) {
    const u32 at = slot * 2u + layer, frames = lay_frames[at], ch = lay_stereo[at] + 1u;
    char t[40];
    PaneDraw pane_(canvas, WAVE_X, y0, WAVE_W, h);         // drawn on the slab, laid down when this returns
    const char* info = info_text;
    struct Info { void* c; const char* s; int n, y; ~Info() {   // v0.16: last, over the wave and markers
        const int w = 6 * n - 1, x = WAVE_X + WAVE_W - 3 - w;
        pbox(c, x - 2, y - 1, w + 4, 9, INFO_BACK); ptext(c, x, y, s, INFO_INK, 1); } } info_ = {canvas, info, (int)info_n, y0 + 3};
    const int g = il_weight(32767, il_clamp(m[vi(layer, V_VOL)], 0, 73));   // the layer's level as render takes it (MIX aside)
    IlLayer L; L.frames = frames;
    spans_of(m, (u32)MORES, layer, frames, &L);
    // the loop's points as set, also while the loop is off, held to the layer
    u32 ls = pos_of(m, layer, F_LSTART), le = pos_of(m, layer, F_LEND) + 1u;
    if (le > frames) le = frames;
    if (ls >= le) ls = le - 1u;
    const int loop_on = L.loop_end > L.loop_start;
    if (loop_on) { ls = L.loop_start; le = L.loop_end; }
    u32 xf0 = 0, xf1 = 0;                                  // the crossfade's zone, as render takes it
    if (loop_on) {
        L.mode = mode_of(m[vi(layer, V_MODE)]); L.fade = (u32)il_clamp(m[M_FADE + layer], 0, 100);
        const u32 xn = il_xf_len(&L);
        if (xn) { xf0 = L.mode == (u32)IL_BWD ? ls : le - xn; xf1 = xf0 + xn; }
    }
    const u32 marks[4] = {L.play_start, L.play_end - 1u, ls, le - 1u};
    const unsigned c_mark[4] = {KNOB_COLOUR[2u * layer], KNOB_COLOUR[2u * layer + 1u], LIGHT[2u * layer], LIGHT[2u * layer + 1u]};
    const int half = h / 2 - 1, mid = y0 + h / 2;
    if (zoomed < 4u) {                                     // zoom: 448 frames, one a column, around the point turned with shift
        const u32 field = field_of((u32)loop_view, zoomed);
        const u32 p = field == (u32)F_START ? marks[0] : field == (u32)F_END ? marks[1] : field == (u32)F_LSTART ? marks[2] : marks[3];
        // v0.15 (Krikor): the loop end zoomed shows the loop's join, as the Illusions plugin's LOOP FINE view: the frames up
        // to the loop end on the left half, the frames from the loop start on the right; what plays across the jump (read
        // right to left: bwd's jump). Every other point: 448 frames around it.
        const u32 hw = (u32)WAVE_W / 2u, splice = field == (u32)F_LEND, NONE = 0xffffffffu;
        const u32 from = splice ? (le > hw ? le - hw : 0u) : (p > hw ? p - hw : 0u);
        auto f_at = [&](u32 x) -> u32 {                     // the frame in column x, NONE for none
            if (!splice) return from + x < frames ? from + x : NONE;
            if (x < hw) return le + x >= hw ? le + x - hw : NONE;
            return ls + (x - hw) < frames ? ls + (x - hw) : NONE;
        };
        auto x_at = [&](u32 f, int right_first) -> u32 {    // the column of frame f, NONE when not shown
            if (!splice) return f >= from && f < from + (u32)WAVE_W ? f - from : NONE;
            const u32 l = f < le && f + hw >= le ? f + hw - le : NONE, r = f >= ls && f - ls < hw ? hw + (f - ls) : NONE;
            return right_first ? (r != NONE ? r : l) : (l != NONE ? l : r);
        };
        const u8* d = region(slot, layer) + (u32)HEAD;
        for (u32 x = 0; x < (u32)WAVE_W; ++x) {
            const u32 f = f_at(x);
            if (f == NONE) continue;
            const u32 in = f >= L.play_start && f < L.play_end;
            if (loop_on && f >= ls && f < le) pbox(canvas, WAVE_X + (int)x, y0, 1, h, LOOPC);
            if (xf1 > xf0) {                               // v0.12: the crossfade shaded under its ramps
                const u32 n = xf1 - xf0, back = xf0 == ls, s0 = back ? le : ls - n;
                const u32 a = f >= xf0 && f < xf1 ? xf0 : (f >= s0 && f < s0 + n ? s0 : 0xffffffffu);
                if (a != 0xffffffffu) {
                    const int rising = a == xf0 ? (back ? 1 : 0) : (back ? 0 : 1), k = (int)il_udiv((f - a) * (u32)(h - 2), n);
                    const int yy = rising ? y0 + h - 2 - k : y0 + k;
                    pbox(canvas, WAVE_X + (int)x, yy, 1, y0 + h - yy, FADEC);
                }
            }
            u32 hot = 0; const int y = wave_y(mid, half, d[f * ch], g, &hot);
            pbox(canvas, WAVE_X + (int)x, y < mid ? y : mid, 1, (y < mid ? mid - y : y - mid) + 1, !in ? WAVE_OFF : hot ? HOT : WAVE);
            if (xf1 > xf0) {                               // v0.12: the crossfade's ramps over the wave
                const u32 n = xf1 - xf0, back = xf0 == ls, s0 = back ? le : ls - n;
                const u32 a = f >= xf0 && f < xf1 ? xf0 : (f >= s0 && f < s0 + n ? s0 : 0xffffffffu);
                if (a != 0xffffffffu) {
                    const int rising = a == xf0 ? (back ? 1 : 0) : (back ? 0 : 1), k = (int)il_udiv((f - a) * (u32)(h - 2), n);
                    pbox(canvas, WAVE_X + (int)x, rising ? y0 + h - 2 - k : y0 + k, 1, 1, WHITE);
                }
            }
        }
        for (u32 k = 0; k < 4u; ++k) {
            const u32 x = x_at(marks[k], k == 2u);
            if (x != NONE) tick(canvas, WAVE_X + (int)x - (splice && k == 3u ? 1 : 0), y0, h, c_mark[k], k >= 2u);
        }
        { const u32 x = x_at(p, 0); if (x != NONE) pbox(canvas, WAVE_X + (int)x, y0, 1, 4, KNOB_COLOUR[3]); }
        if (splice) {                                      // the join's other side: the loop start, in its knob's colour
            pos_text(t, ls); ptext(canvas, WAVE_X + (int)hw + 6, y0 + 2, t, KNOB_COLOUR[2u * layer], 1);
        }
        pos_text(t, p); ptext(canvas, WAVE_X + 14, y0 + 2, t, KNOB_COLOUR[3], 1);
        return;
    }
    if (loop_on) {
        pbox(canvas, x_of(ls, frames), y0, x_of(le, frames) - x_of(ls, frames) + 1, h, LOOPC);
        if (xf1 > xf0) {                                   // v0.12: the crossfade shaded under its ramps
            const u32 n = xf1 - xf0, back = xf0 == ls, s0 = back ? le : ls - n;
            ramp_shade(canvas, x_of(xf0, frames), x_of(xf1, frames), y0, h, back ? 1 : 0);
            ramp_shade(canvas, x_of(s0, frames), x_of(s0 + n, frames), y0, h, back ? 0 : 1);
        }
    }
    const int xs = x_of(L.play_start, frames), xe = x_of(L.play_end, frames);   // v0.4: outside the start and end: the wave in grey
    if (view_key[layer] != 0)
        for (u32 x = 0; x < view_done[layer]; ++x) {
            u32 hot = 0;
            const int hi = wave_y(mid, half, view_hi[layer][x], g, &hot), lo = wave_y(mid, half, view_lo[layer][x], g, &hot);
            const int px = WAVE_X + (int)x, top = hi < mid ? hi : mid, bottom = lo > mid ? lo : mid;
            pbox(canvas, px, top, 1, bottom - top + 1, !(px >= xs && px < xe) ? WAVE_OFF : hot ? HOT : WAVE);
        }
    if (xf1 > xf0) {                                       // v0.11: the ramps over the wave: the loop's sound fades out over the
        const u32 n = xf1 - xf0, back = xf0 == ls;         // zone (fwd: the loop's end) while the frames it mixes in fade in
        const u32 s0 = back ? le : ls - n;
        ramp(canvas, x_of(xf0, frames), x_of(xf1, frames), y0, h, back ? 1 : 0, WHITE);
        ramp(canvas, x_of(s0, frames), x_of(s0 + n, frames), y0, h, back ? 0 : 1, WHITE);
    }
    if (loop_on) {                                         // v0.14: the loop as the plugin draws it, a dimension line
        const int a = x_of(ls, frames), b = x_of(le, frames), yd = y0 + h - 5;
        for (int x = a + 4; x < b - 3; x += 3) pbox(canvas, x, yd, 1, 1, INK);
        pbox(canvas, a + 1, yd, 1, 1, INK); pbox(canvas, a + 2, yd - 1, 1, 3, INK); pbox(canvas, a + 3, yd - 2, 1, 1, INK); pbox(canvas, a + 3, yd + 2, 1, 1, INK);
        pbox(canvas, b - 2, yd, 1, 1, INK); pbox(canvas, b - 3, yd - 1, 1, 3, INK); pbox(canvas, b - 4, yd - 2, 1, 1, INK); pbox(canvas, b - 4, yd + 2, 1, 1, INK);
        if (b - a > 44) { const int lx = ((a + b) >> 1) - 13; pbox(canvas, lx, yd - 4, 27, 9, LABEL); ptext(canvas, lx + 2, yd - 3, "loop", INK, 1); }
    }
    tick(canvas, x_of(ls, frames), y0, h, c_mark[2], 1); tick(canvas, x_of(le, frames) - 2, y0, h, c_mark[3], 1);
    tick(canvas, xs, y0, h, c_mark[0], 0); tick(canvas, xe - 2, y0, h, c_mark[1], 0);
    if (loop_view == VIEW_LOOP && !loop_on) ptext(canvas, WAVE_X + 14, y0 + 2, "loop off", GREY, 1);
}
// v0.10: layer 2 without a sample of its own (it plays layer 1's); v0.16: "2 drop here" flat under layer 1's pane when
// it is the drop layer (white), else "2" (grey)
static void paint_strip2(void* canvas, int y0) {
    item(IT_TEXT1);
    const int target = (drop_target & 1u) == 1u;
    ptext(canvas, WAVE_X, y0, target ? "2 drop here" : "2", target ? WHITE : GREY, 1);
}

// v0.16: the status line on the help band, in place of the help line while it shows (over the values and names it
// would hide them now that they sit lower)
static void status_line(void* canvas, const char* text, unsigned colour, int scale) {
    pg_outline = 0; centred(canvas, 240, HELP_Y, text, colour, scale); pg_outline = 1;
}
static u32 erase_armed, erase_armed_at, erase_armed_slot, erase_armed_layer;
enum { ERASE_WINDOW = 180 };                              // frames (about 3 s) for the second shift + grey click

static char val_t[4][24]; static unsigned val_c[4]; static int val_most[4];   // v0.16: the values, drawn after the names
static void val_put(u32 k, const char* t, unsigned colour, int most) {
    u32 i = 0; for (; t[i] && i < 23u; ++i) val_t[k][i] = t[i];
    val_t[k][i] = 0; val_c[k] = colour; val_most[k] = most;
}
static void paint(void* canvas, u32 where, u32 how, u32 shift) {
    int v[PARAMS], m[MORES];
    for (u32 i = 0; i < (u32)PARAMS; ++i) if (op1f_param_heard(&op1f_card_illusions, ASK_ENGINE, where, i, &v[i]) != 0) v[i] = 0;
    for (u32 i = 0; i < (u32)MORES; ++i) if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, i, &m[i]) != 0) m[i] = 0;
    const u32 z = (loop_view == VIEW_LOOP || loop_view == VIEW_EDIT) && shift ? zoom_knob : 4u;     // shift held in LOOP / EDIT: the point last turned, zoomed
    if (lay_frames[where * 2u + 1u] == 0u) {                 // v0.10: layer 2 plays layer 1's sample: layer 1 taller, layer 2 a line
        paint_layer(canvas, where, 0, WAVE1_Y, WAVE_TALL, m, z < 4u && (z >> 1) == 0u ? z : 4u);
        paint_strip2(canvas, STRIP2_Y);
    } else {
        paint_layer(canvas, where, 0, WAVE1_Y, WAVE_H, m, z < 4u && (z >> 1) == 0u ? z : 4u);
        paint_layer(canvas, where, 1, WAVE2_Y, WAVE_H, m, z < 4u && (z >> 1) == 1u ? z : 4u);
    }
    static const char N_MAIN[4][12] = {"freq", "reso", "osc2 detune", "layer mix"}, N_SHIFT[4][12] = {"srate khz", "semi ", "volume ", "mode "};   // v0.11; v0.19 (Krikor): "srate khz", "semi", the units on the name lines
    const u32 dl = drop_target & 1u;                     // v0.4: the shift page edits the drop layer
    static const char N_LOOP[4][12] = {"loop st 1", "loop end 1", "loop st 2", "loop end 2"}, N_EDIT[4][8] = {"start 1", "end 1", "start 2", "end 2"};
    char t[16];
    for (u32 k = 0; k < 4u; ++k) {
        item(IT_VALUE + k);
        const char* name;
        if (loop_view == VIEW_INPUT) {
            static const char MOD_NAME[IL_MODS][8] = {"ring", "fm", "am", "sync"};   // v0.18
            name = k == 0u ? "drive" : k == 1u ? "stereo cut" : k == 2u ? "auto pan" : MOD_NAME[il_clamp(m[M_MODT], 0, IL_MODS - 1)];
            if (k == 0u) { u32 n = put_int(t, m[M_DRIVE]); t[n++] = 'd'; t[n++] = 'b'; t[n] = 0; }   // v0.19: "30db", no '+' (0..30 only: 3x always)
            else if (k == 1u) { const char* f = m[M_FOLD] == FOLD_L ? "l" : m[M_FOLD] == FOLD_R ? "r" : "l+r"; u32 i = 0; for (; f[i]; ++i) t[i] = f[i]; t[i] = 0; }   // v0.19: "l+r", no spaces (4 characters at most: the page stays at 3x)
            else { const int w = il_clamp(m[k == 2u ? (u32)M_PAN : (u32)M_MOD], 0, 100); if (w) put_int(t, w); else { t[0] = 'o'; t[1] = 'f'; t[2] = 'f'; t[3] = 0; } }   // v0.17 AUTO PAN, v0.18 the modulation
            val_put(k, t, KNOB_COLOUR[k], 3);
        } else if (loop_view == VIEW_LOOP && fade_edit && (k & 1u) == 0u) {   // v0.10: the loop's crossfade, % of the loop
            static const char N_FADE[2][8] = {"fade 1", "fade 2"};
            name = N_FADE[k >> 1];
            u32 n = put_int(t, il_clamp(m[M_FADE + (k >> 1)], 0, 100)); t[n++] = '%'; t[n] = 0;
            {   // v0.11: and its length as render takes it, in ms, under the name ("fade 1 85ms"; "fade 1 off" without a loop)
                const u32 l = k >> 1, at = where * 2u + l, fr = lay_frames[at] ? lay_frames[at] : lay_frames[where * 2u];
                IlLayer L; L.frames = fr; spans_of(m, (u32)MORES, l, fr, &L);
                L.mode = mode_of(m[vi(l, V_MODE)]); L.fade = (u32)il_clamp(m[M_FADE + l], 0, 100);
                const u32 xn = fr ? il_xf_len(&L) : 0u, st = lay_st[lay_frames[at] ? at : where * 2u];
                static char nm[2][20]; u32 j = 0; for (const char* c = N_FADE[l]; *c; ++c) nm[l][j++] = *c;
                nm[l][j++] = ' ';
                if (!xn) { nm[l][j++] = 'o'; nm[l][j++] = 'f'; nm[l][j++] = 'f'; }
                else { j += put_int(nm[l] + j, (int)il_udiv(xn * st + 500u, 1000u)); nm[l][j++] = 'm'; nm[l][j++] = 's'; }
                nm[l][j] = 0; name = nm[l];
            }
            val_put(k, t, m[mi(k >> 1, F_LOOP)] ? KNOB_COLOUR[k] : GREY, 3);
        } else if (loop_view) {
            const u32 layer = k >> 1;
            name = loop_view == VIEW_EDIT ? N_EDIT[k] : N_LOOP[k];
            pos_value(t, where, layer, field_of((u32)loop_view, k), m, shift);   // v0.16: a time; in samples with shift
            const int on = loop_view == VIEW_EDIT || m[mi(layer, F_LOOP)];
            val_put(k, t, on ? KNOB_COLOUR[k] : GREY, 3);
        } else if (shift) {
            static char named[4][16];
            u32 n = 0; for (; N_SHIFT[k][n]; ++n) named[k][n] = N_SHIFT[k][n];
            if (k) named[k][n++] = (char)('1' + dl);
            if (k == 2u) { named[k][n++] = ' '; named[k][n++] = 'd'; named[k][n++] = 'b'; }   // v0.19: "volume 1 db" (the value without its unit)
            if (k == 1u) {                               // v0.19 (Krikor): TUNE's cents on the name line ("semi 1 -15c"; fine: "fine 1 -15c"),
                const int x = il_clamp(m[vi(dl, V_TUNE)], -1200, 1200) + 1250, c = x - 100 * ((x * 5243) >> 19) - 50;   // as tune_text
                if (tune_fine) { named[k][0] = 'f'; named[k][1] = 'i'; named[k][2] = 'n'; named[k][3] = 'e'; }   // (was "tune 1 fine")
                if (c || tune_fine) { named[k][n++] = ' '; if (c > 0) named[k][n++] = '+'; n += put_int(named[k] + n, c); named[k][n++] = 'c'; }
            }
            named[k][n] = 0; name = named[k];
            if (k == 0u) { int st = 95; op1f_param_get(&op1f_card_illusions, ASK_ENGINE, where, P_RATE, &st); rate_text(t, rate_st(st)); u32 j = 0; while (t[j]) ++j; if (j) t[j - 1] = 0; }   // v0.19: "25.0" (the k in the name)   // v0.15: turned the other way   // v0.10: as set (heard moved it during notes)
            else if (k == 2u) { vol_text(t, m[vi(dl, V_VOL)]); if (t[1] != 'i') { u32 j = 0; while (t[j]) ++j; t[j - 2] = 0; } }   // v0.19: "+24" ("-inf" as is)
            else if (k == 1u) { tune_text(t, m[vi(dl, V_TUNE)]); for (u32 j = 0; t[j]; ++j) if (t[j] == 's') { t[j] = 0; break; } }   // v0.19: the semitones ("-12"); "st" and the cents on the name line
            else {                                       // v0.10: layer 2 without its sample plays layer 1's way
                const int as1 = dl == 1u && lay_frames[where * 2u + 1u] == 0u;
                const char* mn = as1 ? "as 1" : MODE_NAME[mode_index(m[vi(dl, V_MODE)])]; u32 i = 0; for (; mn[i]; ++i) t[i] = mn[i]; t[i] = 0;
            }
            val_put(k, t, KNOB_COLOUR[k], 3);           // v0.19: 4 characters at most ("25.0", "-12", "+24", "-inf", "fbwd", "as 1"): 3x always
        } else if (k == 3u && out_edit) {                   // v0.15: OUTPUT on the red knob
            name = "output";
            const int db = il_clamp(m[M_OUT], 0, OUT_DB_MOST); u32 n = 0;
            n += put_int(t + n, db); t[n++] = 'd'; t[n++] = 'b'; t[n] = 0;   // v0.19: "24db", no '+' (0..24 only: 3x always)
            val_put(k, t, KNOB_COLOUR[k], 3);
        } else {
            name = N_MAIN[k];
            put_int(t, v[k]);
            val_put(k, t, KNOB_COLOUR[k], 3);
        }
        item(IT_NAME + k);
        centred_on(canvas, k, NAME_Y, name, GREY, 1);
    }
    {   // v0.16: the four values at one size, the biggest at which each fits its column (the positions of LOOP / EDIT, up to
        // 8 characters, always at the font's size); in the middle of the band y 160-180
        int sc = 3;
        for (u32 k = 0; k < 4u; ++k) {
            if (val_most[k] < 3) continue;
            int n = 0; while (val_t[k][n]) ++n;
            while (sc > 1 && (6 * n - 1) * sc > (int)VALUE_W_MOST) --sc;
        }
        for (u32 k = 0; k < 4u; ++k) {
            item(IT_VALUE + k);
            const int s1 = val_most[k] < sc ? val_most[k] : sc;
            centred_on(canvas, k, VALUE_Y + ((21 - 7 * s1) >> 1), val_t[k], val_c[k], s1);
        }
    }
    item(IT_HELP); pg_outline = 0;                       // v0.14: the help line on its dark band, no edge
    const int status_up = status[0] || drop_refused;     // v0.16: the status line takes the band while it shows
    if (status_up) {}
    else if (loop_view == VIEW_LOOP) centred(canvas, 240, HELP_Y, fade_edit ? "loop fades  blue/grey: fade 1/2  red click: loop starts  shift+red: main"
                                                                         : "loop  blue/grey click: on/off  red click: fades  shift+red: main", GREY, 1);   // v0.17
    else if (loop_view == VIEW_EDIT) centred(canvas, 240, HELP_Y, "edit: start, end  shift: fine, zoom  shift+red click: loop", GREY, 1);
    else if (loop_view == VIEW_INPUT) centred(canvas, 240, HELP_Y, "advanced  drive, stereo cut: next drop  osc2 mod  shift+red: type  blue: back", GREY, 1);
    else if (loop_view == VIEW_NONE && !shift) centred(canvas, 240, HELP_Y, out_edit ? "grey click: drop layer  red click: layer mix  shift+red: edit  shift+blue: input"
                                                                                  : "grey click: drop layer  red click: output  shift+red: edit  shift+blue: input", GREY, 1);
    else if (loop_view == VIEW_NONE && shift) {                   // v0.4
        const int armed = erase_armed && erase_armed_slot == where && erase_armed_layer == dl;
        centred(canvas, 240, HELP_Y, armed ? (dl ? "shift + grey click again: erase layer 2" : "shift + grey click again: erase layer 1")
                                                  : (dl ? (tune_fine ? "layer 2  tune fine: cents  shift + ochre click: semitones  grey click x2: erase" : "layer 2  shift + ochre click: tune fine  shift + grey click twice: erase") : (tune_fine ? "layer 1  tune fine: cents  shift + ochre click: semitones  grey click x2: erase" : "layer 1  shift + ochre click: tune fine  shift + grey click twice: erase")),
                armed ? KNOB_COLOUR[3] : GREY, 1);
    }
    item(IT_STATUS);                                     // v0.14: the status line on a dark box of its own
    if (status[0]) {
        char line[64]; u32 n = 0;
        for (; status[n] && n < 40u; ++n) line[n] = status[n];
        if (job.kind == JOB_FEED && job.frames) { line[n++] = ' '; n += put_int(line + n, (int)il_udiv(job.pos * 100u, job.frames)); line[n++] = '%'; }
        line[n] = 0;
        status_line(canvas, line, WHITE, 1);
    } else if (drop_refused) {                               // v0.3: a Lift on this page copies the sound and replaces the tape cut
        status_line(canvas, drop_refused == OP1F_EMPTY ? "drop: no tape cut on the clipboard: lift it on the tape again" :
                drop_refused == OP1F_BUSY ? "drop: busy, try again" : drop_refused == IL_NO_ANSWER ? "drop: the unit did not answer, try again" :
                drop_refused == OP1F_TOO_LARGE ? "drop: the cut is too long" : "drop: refused", KNOB_COLOUR[3], 1);
    }
    item(IT_HELP);
    if (how & (u32)OP1F_SHOWN_OFF) centred(canvas, 240, HELP_Y, "switched off", KNOB_COLOUR[3], 1);
    if (!pool) centred(canvas, 240, HELP_Y, said_memory ? "no memory for the layers" : "waiting for memory", KNOB_COLOUR[3], 1);
    pg_outline = 1;
}

// ---------------------------------------------------------------- v0.16: the freespace page and the held page
// Krikor (2026-12-18, graphics/freespace, direction B kept: anim_B3): a plain page (black, the help line on a dark band
// at the bottom) with, in the free middle under the panes, the pixel-art metabolist building moving like an Escher
// model and six little people (illusions_fs.h, from graphics/freespace/gen_fs_data.py): a 96-step loop, a step every
// 60 ms, moving while the shown sound plays (v0.19; always moving before). The building is kept as an 8-bit box (FS_W x FS_H palette indices); each step writes its
// changed runs into it, and each of the display's two pictures keeps the rows changed since it was last painted. A note
// begun (render's count, skin_notes) sets the note level e to 1; e falls by e^(-t / 360 ms) (the mockup's); its 7 steps
// (0, 1/6 .. 1) are 7 palettes: a change repaints only the note part (halo, lit ports, the turning capsule's window).
// The held page as v0.14's: each part's check word and rectangle; where something changed the background is put back
// (compose: black, the band, the building) and the parts it meets are painted again.
enum { BAND_Y = 213, FS_BAND = 8, DIRTY_MOST = 96 };
static const unsigned BAND = OP1F_COLOUR(12, 12, 14);       // the help line's band (graphics/freespace/mock_layout.py)
#define fs_strip pane_buf                                    // the building laid down (565): the panes' buffer, free here
static unsigned char fs_box[FS_H * FS_W];                  // the building now, palette indices
static unsigned char fs_lo[2][FS_H], fs_hi[2][FS_H];        // each picture: the columns changed in a row since it was painted (hi 0: none)
static u32 skin_ready;
static struct { u32 f, acc, ms, notes, e16, level, snd; } sk;   // the step shown (0..95), ms into it, the clock, notes seen, e (1/65536), its level 0..6;
                                                            // v0.19: render's count of sounding blocks last seen
static PgRec pg_rec[2][IT_COUNT];
static u32 rec_level[2], rec_valid[2], rec_sig[2];
static int dirty[DIRTY_MOST][4], dirty_n, dirty_all;
static u32 skin_full, skin_held, skin_said, skin_mask;     // frames drawn whole / held, for the log

static void skin_start(void) {
    for (u32 i = 0; i < (u32)(FS_H * FS_W); ++i) fs_box[i] = FS_KEY[i];
    for (u32 p = 0; p < 2u; ++p) for (u32 y = 0; y < (u32)FS_H; ++y) { fs_lo[p][y] = 255; fs_hi[p][y] = 0; }
    sk.f = 0; sk.acc = 0; sk.e16 = 0; sk.level = 0;
    skin_ready = 1;
}
// one step on: the runs of step f written into the box, the rows they take marked for both pictures
static void fs_step_to(u32 f) {
    const unsigned char* p = FS_RUNS + FS_AT[f];
    while (*p != 255u) {
        const u32 y = p[0], x = p[1], n = p[2]; p += 3;
        unsigned char* d = fs_box + y * (u32)FS_W + x;
        for (u32 k = 0; k < n; ++k) d[k] = p[k];
        p += n;
        for (u32 q = 0; q < 2u; ++q) { if (x < fs_lo[q][y]) fs_lo[q][y] = (unsigned char)x; if (x + n > fs_hi[q][y]) fs_hi[q][y] = (unsigned char)(x + n); }
    }
    sk.f = f;
}
static int meets(int x0, int y0, int x1, int y1, int a0, int b0, int a1, int b1) { return x0 < a1 && a0 < x1 && y0 < b1 && b0 < y1; }
// the building's pixels in [x0, x1) x [y0, y1) (screen, inside its box) laid down at the level shown
static_assert((int)FS_W * (int)FS_H <= (int)PANE_MOST, "the building's box fits the panes' buffer");
static void fs_blit(void* canvas, int x0, int y0, int x1, int y1) {
    const unsigned short* pal = FS_565 + sk.level * (u32)FS_PAL;
    const int w = x1 - x0;
    for (int y = y0; y < y1; ++y) {
        const unsigned char* s = fs_box + (y - FS_Y) * FS_W + (x0 - FS_X); unsigned short* d = fs_strip + (y - y0) * w;
        for (int k = 0; k < w; ++k) d[k] = pal[s[k]];
    }
    op1f_paint_block(canvas, x0, y0, w, y1 - y0, fs_strip, w, -1);
}
// the background put back over (x, y, w, h): black, the help band from BAND_Y, the building in its box
static void compose(void* canvas, int x, int y, int w, int h) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > 480) w = 480 - x;
    if (y + h > 224) h = 224 - y;
    if (w <= 0 || h <= 0) return;
    const int x1 = x + w, y1 = y + h;
    if (y1 > BAND_Y) { const int a = y > BAND_Y ? y : BAND_Y; op1f_paint_box(canvas, x, a, w, y1 - a, BAND); }
    const int ye = y1 < BAND_Y ? y1 : BAND_Y;              // above the band: black, but the building's box
    if (ye <= y) return;
    const int bx0 = x > FS_X ? x : FS_X, bx1 = x1 < FS_X + FS_W ? x1 : FS_X + FS_W;
    const int by0 = y > FS_Y ? y : FS_Y, by1 = ye < FS_Y + FS_H ? ye : FS_Y + FS_H;
    if (bx1 <= bx0 || by1 <= by0) { op1f_paint_box(canvas, x, y, w, ye - y, 0); return; }
    if (by0 > y) op1f_paint_box(canvas, x, y, w, by0 - y, 0);
    if (ye > by1) op1f_paint_box(canvas, x, by1, w, ye - by1, 0);
    if (bx0 > x) op1f_paint_box(canvas, x, by0, bx0 - x, by1 - by0, 0);
    if (x1 > bx1) op1f_paint_box(canvas, bx1, by0, x1 - bx1, by1 - by0, 0);
    fs_blit(canvas, bx0, by0, bx1, by1);                  // the whole box fits the strip (static_assert below)
}
// v0.14: the background put back where no pane's slab will cover it (a pane in a rect that is put back is always
// painted again in the same frame: its slab is opaque)
static void compose_out(void* canvas, int x0, int y0, int x1, int y1, int from) {
    if (x1 <= x0 || y1 <= y0) return;
    for (int i = from; i < pane_n; ++i) {
        const int px0 = pane_x[i], py0 = pane_y[i], px1 = pane_x[i] + pane_w[i], py1 = pane_y[i] + pane_h[i];
        if (!meets(x0, y0, x1, y1, px0, py0, px1, py1)) continue;
        compose_out(canvas, x0, y0, x1, py0 > y0 ? py0 : y0, i + 1);                    // above
        compose_out(canvas, x0, py1 < y1 ? py1 : y1, x1, y1, i + 1);                    // below
        const int a = py0 > y0 ? py0 : y0, b = py1 < y1 ? py1 : y1;
        compose_out(canvas, x0, a, px0 < x1 ? px0 : x1, b, i + 1);                      // left
        compose_out(canvas, px1 > x0 ? px1 : x0, a, x1, b, i + 1);                      // right
        return;
    }
    compose(canvas, x0, y0, x1 - x0, y1 - y0);
}
static void dirty_add(int x0, int y0, int x1, int y1) {
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > 480) x1 = 480;
    if (y1 > 224) y1 = 224;
    if (x1 <= x0 || y1 <= y0) return;
    if (dirty_n >= (int)DIRTY_MOST) { dirty_all = 1; return; }
    dirty[dirty_n][0] = x0; dirty[dirty_n][1] = y0; dirty[dirty_n][2] = x1; dirty[dirty_n][3] = y1; ++dirty_n;
}

// the building's clock: a step every FS_STEP_MS (after the page was away: no jump, at most two steps a frame); the note
// level from render's count of notes begun. v0.19 (Krikor): the building moves only while the shown sound plays (render's
// count of blocks with a voice sounding moved since the last frame: from a note's start to the end of its release); it
// stays on its step otherwise, and goes on from there with the next sound
static void skin_step(const Op1fFrame* now, u32 where) {
    const u32 ms = now->ms;
    u32 dms = ms - sk.ms; if (dms > 100u) dms = 100u;
    sk.ms = ms;
    const u32 snd = skin_sounding[where];                  // v0.19: moving only while the sound plays
    const int playing = snd != sk.snd; sk.snd = snd;
    if (playing) sk.acc += dms;
    while (sk.acc >= (u32)FS_STEP_MS) { sk.acc -= (u32)FS_STEP_MS; fs_step_to(sk.f + 1u == (u32)FS_LOOP ? 0u : sk.f + 1u); }
    const u32 nts = skin_notes[where];
    if (nts != sk.notes) { sk.notes = nts; sk.e16 = 65536u; }
    else if (sk.e16) { const u32 fall = (sk.e16 * dms * 182u) >> 16; sk.e16 = fall >= sk.e16 ? 0u : sk.e16 - (fall ? fall : 1u); }   // 182/65536: 1/360 ms
    sk.level = (sk.e16 * 6u + 32768u) >> 16;              // 0..6, rounded (the mockup's lit rows: int(e x 6 + .5))
}

// the page's panes for the shown sound: two, or layer 1 tall when layer 2 plays layer 1's sample (v0.10)
static void panes_of(u32 where) {
    pane_x[0] = pane_x[1] = WAVE_X; pane_w[0] = pane_w[1] = WAVE_W;
    if (lay_frames[where * 2u + 1u] == 0u) { pane_n = 1; pane_y[0] = WAVE1_Y; pane_h[0] = WAVE_TALL; }
    else { pane_n = 2; pane_y[0] = WAVE1_Y; pane_h[0] = WAVE_H; pane_y[1] = WAVE2_Y; pane_h[1] = WAVE_H; }
}
static void pg_clear(void) { for (u32 i = 0; i < (u32)IT_COUNT; ++i) { pg_now[i].hash = 2166136261u; pg_now[i].x0 = pg_now[i].y0 = pg_now[i].x1 = pg_now[i].y1 = 0; } }

// what the whole page is drawn from: when it is what the picture in hand was painted from, no part needs working out
static u32 page_sig(u32 where, u32 how, u32 shift) {
    u32 k = sig_mix(2166136261u, where); k = sig_mix(k, how); k = sig_mix(k, shift ? 1u : 0u);
    for (u32 i = 0; i < (u32)PARAMS; ++i) { int v = 0; op1f_param_heard(&op1f_card_illusions, ASK_ENGINE, where, i, &v); k = sig_mix(k, (u32)v); }
    { int st = 0; op1f_param_get(&op1f_card_illusions, ASK_ENGINE, where, P_RATE, &st); k = sig_mix(k, (u32)st); }
    for (u32 i = 0; i < (u32)MORES; ++i) { int v = 0; op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, i, &v); k = sig_mix(k, (u32)v); }
    for (u32 l = 0; l < 2u; ++l) { const u32 at = where * 2u + l; k = sig_mix(k, lay_frames[at]); k = sig_mix(k, lay_st[at]); k = sig_mix(k, lay_stereo[at]); k = sig_mix(k, view_key[l]); k = sig_mix(k, view_done[l]); }
    k = sig_mix(k, imports_done); k = sig_mix(k, (u32)loop_view); k = sig_mix(k, fade_edit); k = sig_mix(k, tune_fine); k = sig_mix(k, zoom_knob);
    k = sig_mix(k, drop_target); k = sig_mix(k, out_edit); k = sig_mix(k, (u32)drop_refused); k = sig_mix(k, pool ? 1u : 0u); k = sig_mix(k, said_memory);
    k = sig_mix(k, job.kind); k = sig_mix(k, job.pos); k = sig_mix(k, job.frames);
    k = sig_mix(k, erase_armed); k = sig_mix(k, erase_armed_slot); k = sig_mix(k, erase_armed_layer);
    for (u32 i = 0; i < sizeof status && status[i]; ++i) k = sig_mix(k, (u32)(unsigned char)status[i]);
    return k;
}

static void skin_frame(const Op1fFrame* now, u32 where, u32 how) {
    if (!skin_ready) skin_start();
    void* canvas = now->canvas;
    op1f_page_hold(&op1f_card_illusions, 0);
    const u32 pic = op1f_frame_picture(now) & 1u;
    const u32 held = op1f_frame_held(now) && rec_valid[pic];
    skin_step(now, where);
    make_view(where, 0); make_view(where, 1);              // (v0.13 made them in paint)
    panes_of(where);
    const u32 sig = page_sig(where, how, now->shift);
    if (held && sig == rec_sig[pic]) for (u32 i = 0; i < (u32)IT_COUNT; ++i) pg_now[i] = pg_rec[pic][i];   // nothing of the page changed
    else { pg_clear(); pg_mode = 0; pg_paint = 0; paint(canvas, where, how, now->shift); }   // worked out, nothing painted
    dirty_n = 0; dirty_all = !held;
    if (held) {
        for (u32 i = 0; i < (u32)IT_COUNT; ++i) {
            const PgRec* a = &pg_rec[pic][i]; const PgRec* b = &pg_now[i];
            if (a->hash == b->hash) continue;
            const int ha = a->x1 > a->x0, hb = b->x1 > b->x0;
            if (ha && hb && meets(a->x0, a->y0, a->x1, a->y1, b->x0, b->y0, b->x1, b->y1))   // where it was and is: once
                dirty_add(a->x0 < b->x0 ? a->x0 : b->x0, a->y0 < b->y0 ? a->y0 : b->y0, a->x1 > b->x1 ? a->x1 : b->x1, a->y1 > b->y1 ? a->y1 : b->y1);
            else { if (ha) dirty_add(a->x0, a->y0, a->x1, a->y1); if (hb) dirty_add(b->x0, b->y0, b->x1, b->y1); }
        }
        if (rec_level[pic] != sk.level) dirty_add(FS_X + FS_NOTE_X0, FS_Y, FS_X + FS_NOTE_X1, FS_Y + FS_H);   // the note part
        for (int b = 0; b < (int)FS_H; b += FS_BAND) {     // the building's rows changed since this picture: a rect a band of 8 rows
            int x0 = 255, x1 = 0, y0 = -1, y1 = 0;
            for (int y = b; y < b + (int)FS_BAND && y < (int)FS_H; ++y)
                if (fs_hi[pic][y] > fs_lo[pic][y]) { if (fs_lo[pic][y] < x0) x0 = fs_lo[pic][y]; if (fs_hi[pic][y] > x1) x1 = fs_hi[pic][y]; if (y0 < 0) y0 = y; y1 = y + 1; }
            if (x1 > x0) dirty_add(FS_X + x0, FS_Y + y0, FS_X + x1, FS_Y + y1);
        }
    }
    for (u32 y = 0; y < (u32)FS_H; ++y) { fs_lo[pic][y] = 255; fs_hi[pic][y] = 0; }   // this picture now shows the box as it is
    u32 mask = 0;
    if (dirty_all) { compose_out(canvas, 0, 0, 480, 224, 0); mask = (1u << IT_COUNT) - 1u; ++skin_full; }
    else {
        ++skin_held;
        for (int d = 0; d < dirty_n; ++d) compose_out(canvas, dirty[d][0], dirty[d][1], dirty[d][2], dirty[d][3], 0);
        for (u32 i = 0; i < (u32)IT_COUNT; ++i) {
            const PgRec* a = &pg_rec[pic][i]; const PgRec* b = &pg_now[i];
            for (int d = 0; d < dirty_n; ++d)
                if ((b->x1 > b->x0 && meets(b->x0, b->y0, b->x1, b->y1, dirty[d][0], dirty[d][1], dirty[d][2], dirty[d][3])) ||
                    (a->x1 > a->x0 && meets(a->x0, a->y0, a->x1, a->y1, dirty[d][0], dirty[d][1], dirty[d][2], dirty[d][3]))) { mask |= 1u << i; break; }
        }
    }
    skin_mask = mask;
    if (mask) {
        pg_clear(); pg_mode = 1; pg_paint = mask;
        panes_of(where);
        paint(canvas, where, how, now->shift);             // painted: the parts in mask; every part's record worked out again
        pg_mode = 0;
    }
    for (u32 i = 0; i < (u32)IT_COUNT; ++i) if (mask & (1u << i)) pg_rec[pic][i] = pg_now[i];
    // a part not repainted keeps its record; one repainted takes what was painted (the second pass)
    rec_level[pic] = sk.level;
    rec_valid[pic] = 1; rec_sig[pic] = sig;
}

// LOOP: the knobs move layer 1's loop start and end and layer 2's; EDIT: the layers' start and end. Without shift a page
// (256 frames) a step, with shift a frame a step; faster turns take bigger steps.
static int steps_of(int turned_by) { return turned_by >= 0 ? turned_by >> 10 : -((-turned_by) >> 10); }   // / TURN_STEP (1024)
static void apply_views(u32 where) {
    const u32 view = (u32)loop_view;
    if (view == (u32)VIEW_INPUT) {                          // INPUT: DRIVE (blue, a dB a step) and the stereo cut's channel
        if (mod_clicks != mod_clicks_used) {                // v0.18: shift + red click: the next modulation type
            const u32 n = mod_clicks - mod_clicks_used; mod_clicks_used = mod_clicks;
            int t = 0; if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, M_MODT, &t) != 0) t = 0;
            op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, M_MODT, (int)(((u32)il_clamp(t, 0, IL_MODS - 1) + n) % (u32)IL_MODS));
        }
        for (u32 k = 0; k < 4u; ++k) {                      // (ochre, v0.5), both for the next import; v0.17: grey AUTO PAN; v0.18: red the modulation
            const int detents = steps_of(turned[k] - turned_used[k]);
            if (!detents) continue;
            turned_used[k] += detents * TURN_STEP;
            if (k >= 2u) {                                  // v0.17: AUTO PAN 0..100, a step a detent (faster turns: 5 a detent); v0.18: red, the modulation 0..100
                const u32 at = k == 2u ? (u32)M_PAN : (u32)M_MOD;
                int v = 0;
                if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, at, &v) != 0) v = 0;
                op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, at, il_clamp(v + (detents > 1 || detents < -1 ? 5 * detents : detents), 0, 100));
                continue;
            }
            const u32 at = k ? (u32)M_FOLD : (u32)M_DRIVE;
            int v = 0;
            if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, at, &v) == 0)
                op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, at, k ? il_clamp(v + detents, FOLD_MIX, FOLD_R) : il_clamp(v + detents, 0, 30));
        }
        return;
    }
    for (u32 k = 0; k < 4u; ++k) {
        for (u32 fine = 0; fine < 2u; ++fine) {
            volatile int* t = fine ? turned_fine : turned; int* used = fine ? turned_fine_used : turned_used;
            const int detents = steps_of(t[k] - used[k]);
            if (!detents) continue;
            used[k] += detents * TURN_STEP;
            const u32 layer = k >> 1, at = mi(layer, field_of(view, k));
            if (view == (u32)VIEW_LOOP && fade_edit && (k & 1u) == 0u) {   // v0.10: the fade, % of the loop (faster turns: 5 a detent)
                const int a = detents < 0 ? -detents : detents;
                int f = 0;
                if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, (u32)M_FADE + layer, &f) == 0)
                    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, (u32)M_FADE + layer, il_clamp(f + detents * (a >= 3 && !fine ? 5 : 1), 0, 100));
                continue;
            }
            int page = 0, part = 0;
            if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, at, &page) != 0) continue;
            op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, at + 1u, &part);
            const int a = detents < 0 ? -detents : detents, speed = a >= 3 ? 16 : (a == 2 ? 4 : 1);
            const u32 frames = lay_frames[where * 2u + layer];
            const int last = frames ? (int)frames - 1 : 4095 * 256 + 255;
            int p = il_clamp(page * 256 + part, 0, last);          // an end left past the layer's end starts from its last frame
            p = il_clamp(p + detents * speed * (fine ? 1 : 256), 0, last);
            op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, at, p >> 8);
            op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, at + 1u, p & 255);
        }
    }
    for (u32 l = 0; l < 2u; ++l) {
        if (loop_flip[l] == loop_flip_used[l]) continue;
        loop_flip_used[l] = loop_flip[l];
        int on = 0;
        if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, mi(l, F_LOOP), &on) == 0)
            op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, mi(l, F_LOOP), on ? 0 : 1);
    }
}

// v0.4: the shift page, each for the drop layer (v0.11: ochre TUNE, grey VOLUME, red PLAY MODE).
// v0.11 (Krikor): the ochre knob TUNE (a semitone a detent; after shift + ochre click a cent a detent, again: semitones),
// the grey knob VOLUME, the red PLAY MODE. (v0.10's turn with the knob pressed: the unit sends no turns while a knob is
// pressed, log 17.28.13.)
static u32 said_shift, said_turns_at, said_turns, said_turns_shift;
static void apply_shift(u32 where) {
    const u32 layer = drop_target & 1u;

    for (u32 k = 1; k < 4u; ++k) {
        const int detents = steps_of(turned_shift[k] - turned_shift_used[k]);
        if (!detents) continue;
        turned_shift_used[k] += detents * TURN_STEP;
        const u32 at = vi(layer, k == 1u ? (u32)V_TUNE : k == 2u ? (u32)V_VOL : (u32)V_MODE);   // v0.11: ochre TUNE, grey VOLUME, red MODE
        int v = 0;
        const int got = op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, at, &v);
        if (got != 0) { if (said_shift < 200u) { said_shift = said_shift + 1u; op1f_log(2, LOG_FILE, __LINE__, "illusions: shift page: value %u of synth %u not read (%d)", at, where + 1u, got); } continue; }
        const int was = v;
        if (k == 2u) v = il_clamp(v + detents, 0, 73);
        else if (k == 1u) v = il_clamp(v + (tune_fine ? 1 : 100) * detents, -1200, 1200);
        else if (layer == 1u && lay_frames[where * 2u + 1u] == 0u) continue;   // v0.10: layer 2 without its sample plays layer 1's way
        else v = il_clamp(mode_index(v) + detents, 0, N_MODES - 1);
        const int set = op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, at, v);
        int back = -9999; op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, at, &back);
        if (said_shift < 200u) {                              // v0.5: Krikor saw VOLUME not move on the unit (v0.4): each change said
            said_shift = said_shift + 1u;
            op1f_log(3, LOG_FILE, __LINE__, "illusions: shift page: synth %u %s %u: %d detent(s), %d -> %d (set %d, read back %d)", where + 1u,
                     k == 2u ? "volume" : k == 1u ? (tune_fine ? "tune fine" : "tune") : "mode", layer + 1u, detents, was, v, set, back);
        }
    }
}
// v0.4: erase: the first shift + grey click arms it, a second within ERASE_WINDOW frames (same sound, same layer) erases.
// The sound forgets the layer's file (its id 0); the file stays in the folder (the pack deletes nothing).
// v0.15: OUTPUT, a dB a detent, 0..+24 dB
static void apply_out(u32 where) {
    const int detents = steps_of(turned_out - turned_out_used);
    if (!detents) return;
    turned_out_used += detents * TURN_STEP;
    int v = 0;
    if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, M_OUT, &v) != 0) v = 0;
    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, M_OUT, il_clamp(v + detents, 0, OUT_DB_MOST));
}
static u32 erase_clicks_used;
static void apply_erase(u32 where) {
    if (erase_armed && frame_count - erase_armed_at > (u32)ERASE_WINDOW) erase_armed = 0;
    if (erase_clicks == erase_clicks_used) return;
    erase_clicks_used = erase_clicks;
    const u32 layer = drop_target & 1u;
    if (!erase_armed || erase_armed_slot != where || erase_armed_layer != layer) {
        erase_armed = 1; erase_armed_at = frame_count; erase_armed_slot = where; erase_armed_layer = layer;
        return;
    }
    erase_armed = 0;
    const u32 at = where * 2u + layer;
    int id = 0;
    op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, layer ? M_ID2 : M_ID1, &id);
    if (job.kind != JOB_NONE && job.slot == where && job.layer == layer) { job.kind = JOB_NONE; say(""); }   // its load or import stops
    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, layer ? M_ID2 : M_ID1, 0);
    // v0.5 (Krikor): everything of the layer back to its start: loop off, loop start / end, start / end, VOLUME, TUNE, MODE (v0.10: fade)
    static const int STARTS[PER_LAYER - 1] = {0, 0, 0, 4095, 255, 0, 0, 4095, 255};          // F_LOOP .. F_END + 1 (recipe's)
    for (u32 f = 0; f < (u32)F_FILE; ++f) op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, mi(layer, f), STARTS[f]);
    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, vi(layer, V_VOL), 49);
    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, vi(layer, V_TUNE), 0);
    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, vi(layer, V_MODE), IL_FWD);
    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, (u32)M_FADE + layer, 0);   // v0.10
    layer_off(at); have[at].valid = 0;
    if (id > 0) { char name[12]; file_name(name, (u32)id); op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u layer %u erased, its values back to their starts (its file %s stays in the folder)", where + 1u, layer + 1u, name); }
    else op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u layer %u erased, its values back to their starts (it had no file)", where + 1u, layer + 1u);
}

static struct { u32 stood, refusal_said; } page;

extern "C" void illusions_frame(const Op1fFrame* now) OP1F_NAMED("illusions_frame");
extern "C" void illusions_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    ++frame_count;
    if (!page.stood) {
        if (op1f_page_stand_in(&op1f_card_illusions, ASK_ENGINE, 0)) page.stood = 1;
        else if (!page.refusal_said) { page.refusal_said = 1; op1f_log(2, LOG_FILE, __LINE__, "illusions: the base did not take its page"); }
    }
    if (!pool) {
        u8* m = (u8*)op1f_memory(&op1f_card_illusions, ASK_MEMORY);
        if (m) { pool = m; op1f_log(3, LOG_FILE, __LINE__, "illusions: %u layers of %u bytes ready (marks %u %u %u)", (u32)(SLOTS * LAYERS), (u32)REGION, op1f_sample_1, op1f_more_1, op1f_read_part_1); }
        else if (frame_count > 600u && !said_memory) { said_memory = 1; op1f_log(2, LOG_FILE, __LINE__, "illusions: no working memory for the layers yet"); }
    }
    const u32 where = shown_where;
    watch_drop_keys();
    if (pool && !now->disk) {
        watch_drop();
        step_job();
        look_for_work(op1f_riding(&op1f_card_illusions, ASK_ENGINE));
    } else if (now->disk && !said_files) { said_files = 1; say("disk mode: layers wait"); }
    if (now->disk == 0 && said_files) { said_files = 0; if (job.kind == JOB_NONE) say(""); }
    if (where < (u32)SLOTS && loop_view) apply_views(where);
    if (where < (u32)SLOTS && !loop_view) { apply_shift(where); apply_erase(where); apply_out(where); }
    if (frame_count - said_turns_at >= 600u) {               // v0.5: every ~10 s with turns: the main view's ochre / grey / red
        said_turns_at = frame_count;                         // turns seen, and with shift
        const u32 t = turns_seen, ts = turns_shift_seen;
        if (t != said_turns && said_shift < 200u) {
            op1f_log(3, LOG_FILE, __LINE__, "illusions: main view turns of ochre / grey / red: %u, %u with shift (since the start %u, %u)", t - said_turns, ts - said_turns_shift, t, ts);
            said_turns = t; said_turns_shift = ts; said_shift = said_shift + 1u;
        }
    }
    const u32 how = shown_how;
    if (now->page == &op1f_card_illusions && now->canvas != 0 && (how & (u32)OP1F_SHOWN_UP) && where < (u32)SLOTS) skin_frame(now, where, how);
    if (frame_count - skin_said >= 600u && skin_full + skin_held) {   // v0.14: every ~10 s with the page up: frames drawn whole / held
        op1f_log(3, LOG_FILE, __LINE__, "illusions: page %u frames drawn whole, %u held (hold mark %u)", skin_full, skin_held, op1f_hold_1);
        skin_full = skin_held = 0; skin_said = frame_count;
    }
}
