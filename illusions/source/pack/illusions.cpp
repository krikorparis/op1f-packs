// illusions: an Ensoniq Mirage voice (from Illusions) as a synth engine of the OP-1 Field (open-field level 9/10).
// Made for OS 1.7.3 with open-field's base; it names no address of the unit's but, v0.53, the guard's four (il2_guard.h), and changes no place of the firmware.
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
// middle; skin H gone; the sound unchanged), v0.20 (2026-12-18: factory presets, option A: a bundled sound carries a
// code in the hidden value 6 "preset"; a sound with that code and no values of its own gets the preset's more values,
// its layers read from the pack (illusions_presets.h, presets/gen_presets.py), then the code is set back to 0), by Krikor.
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
#include "illusions_imp_bfin.h"                             // v0.33h: the import's chain by hand on the unit (opt/imp33asm/gen_imp.py)
#include "illusions_fs.h"                                 // v0.16: the freespace building (graphics/freespace/gen_fs_data.py)
#include "illusions_presets.h"                            // v0.20: the factory presets (presets/gen_presets.py)

typedef unsigned int u32;
typedef unsigned char u8;

extern "C" const Op1fCard op1f_card_illusions OP1F_NAMED("op1f_card_illusions");
// v0.33: the words the input function's assembly (illusions_keys.h) shares with the C carry fixed assembler names
#ifdef __bfin__
#define IL_SYM(n) __asm__("_ilk_" n) __attribute__((used))
#else
#define IL_SYM(n)
#endif

enum { ASK_ENGINE = 0, ASK_MEMORY = 1, ASK_NOTES = 2, FOLDER = 0, SLOTS = 8, LAYERS = 2, FRAMES = 128 };
enum { P_FREQ = 0, P_RESO = 1, P_DETUNE = 2, P_MIX = 3, P_RATE = 4, P_PRESET = 5, PARAMS = 6 };   // v0.20: value 6, the factory preset's code (no knob turns it)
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
enum { M_MOD = 32, M_MODT = 33, MORES_V18 = 34, MOD_MOST = 100 };
// v0.21 (Krikor): KEYS, the two layers across the keys (EDIT, then a red click): on / off, SPLIT (the fade's centre, a
// note), XFADE (semitones, 0: a hard split), its OFFSET from the split (shift + ochre), each layer's octave, and what the
// modulation does with keys on (0 on, 1 off, 2 follows the fade: IL_KMOD_ in illusions_dsp.h). Layer 2 without a sample
// of its own: no effect.
enum { M_KEYS = 34, M_SPLIT = 35, M_XFADE = 36, M_XOFF = 37, M_OCT1 = 38, M_OCT2 = 39, M_KMOD = 40, MORES_V21 = 41,
       XFADE_MOST = 48, XOFF_MOST = 24, OCT_MOST = 4 };   // v0.22: OCT -4..+4 (was -2..+2)
// v0.23 (Krikor) VEL/KEYS: the KEYS view holds four pages, keymap (v0.21's KEYS) / vel mix / vel det / vel mod; shift + blue
// click goes to the next, a blue click turns the page shown on or off; each keeps its values, all can be on together.
// Each vel page: on, SPLIT (a velocity), XFADE (velocities), grey (vel mix: the way, 0 layer 1 soft -> layer 2 hard, 1 the
// reverse; vel det / vel mod: a signed amount at the top of the curve), red return (v0.24, Krikor: 0 off, 1..127 a time,
// 10 ms .. 9.5 s: after key-up vel mix glides to the other layer, vel det / vel mod back to the knob's own value; v0.23's
// velocity band dropped). Worked out once at a note's start (il_vel_t), the return a block after key-up; keymap and vel
// mix multiply.
enum { KP_KEYS = 0, KP_MIX = 1, KP_DET = 2, KP_MOD = 3, KPAGES = 4,
       VF_ON = 0, VF_SPLIT = 1, VF_XFADE = 2, VF_GREY = 3, VF_RET = 4, PER_VEL = 5, M_VEL = 41, MORES_V23 = 56,
       VXF_MOST = 127, VDET_MOST = 99, VMOD_MOST = 100 };
// v0.33 (Krikor, 2026-12-23): SAMPLING's grey knob, the input path (IL_PATH_ in illusions_dsp.h: mic, comp, line); its red knob
// DRIVE (value 20), v0.33e: -12..+12 dB (v0.33f: -12..+18) of input gain for every path, no compensation; LINE's 0 (+8 dB) = where a full-scale clip
// starts to clip in the analog stages, MIC's 0 (-25.6 dB) gives LINE's level at 0, COMP's (-27.5 dB, v0.33g) 6 dB hotter than its match; a soft clip before the A/D;
// shown white under 0, red from 0. v0.33g (Krikor): a sound starts at 0 on LINE (value 56 "path" starts at 2). An older sound's DRIVE 0..30 reads clamped (v0.33f: over 18 as +18).
enum { M_PATH = 56, MORES_V33 = 57 };
// v0.35 (Krikor): VEL's fade OFFSET from the split (shift + ochre), -64..+64 velocities, one for the three curves (value 58)
enum { M_VOFF = 57, MORES_V35 = 58, VOFF_MOST = 64 };
// v0.40: each layer's file kind: 0 = an old xxxx.ilm (file value in hex, folder "illusions"), 1 = ill_NNNNN.wav (any folder)
enum { M_KIND1 = 58, M_KIND2 = 59, MORES = 60 };
static inline u32 vm(u32 page, u32 field) { return (u32)M_VEL + (page - 1u) * (u32)PER_VEL + field; }   // page 1..3
static_assert((int)IL_PRESET_MORES == (int)MORES, "illusions_presets.h made from this recipe's more values");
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
// A layer's region of the working memory: a 44-byte WAV header (v0.40; the region is the layer's file as it is), then the
// codes. 400,000 codes at most: the unit's longest clip (529,200 mono frames at 44.1 kHz, or 264,600 stereo) at the
// fastest rate (33.3 kHz). An old .ilm (16-byte header) is read 28 bytes in, so its codes land at HEAD too.
enum { HEAD = 44, ILM_HEAD = 16, ILM_AT = HEAD - ILM_HEAD, CODES_MOST = 400128, REGION = 401408 };
enum { BLOCK_LEVEL_9 = 52, FRAME_LEVEL_4 = 40, INPUT_LEVEL_4 = 40, SAMPLE_BYTES = 36 };
enum { FEED_FRAME = 2048, CODES_FRAME = 1600 };          // clip samples imported a frame; codes they give at most

// ---------------------------------------------------------------- what render shares with the frame function
static volatile u32 lay_frames[SLOTS * LAYERS], lay_stereo[SLOTS * LAYERS], lay_st[SLOTS * LAYERS];
static volatile u32 lay_nq[SLOTS * LAYERS];                // v0.19: the layer's gain to full scale as a modulator (32768 / its peak)
static u8* volatile pool;                                 // the working memory, once the base gives it
static volatile u32 quiet[SLOTS] IL_SYM("quiet");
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

// ---------------------------------------------------------------- v0.22: the notes heard (KEYS' note, the keyboard's lit keys)
// Krikor (v0.21 test): with a hard split on c5 some notes took the wrong layer, going up layer 1 went on over the split,
// going down layer 2 went on under it. v0.21 took a note's place from the step of its first block, and the step includes
// glide (level-9.md), so that block still carried the pitch the voice glided from: the note read lags behind the one
// played. v0.22 hears the notes themselves (level 5's "notes": every note the synth is asked to begin, from the
// keyboard, MIDI or a sequencer, with its number), and a voice that begins takes the young heard note not yet taken
// nearest its step (one note: that one, whatever the glide). Once its step stands still two blocks running (the glide
// over; looked at for at most KH_SETTLE blocks) it looks again: the sound's own octave is learned (the step an octave or
// more from the heard note, within a semitone), and if another heard note of the moment matches the step exactly and its
// own does not (a chord whose notes the first blocks mixed up) it takes that one. Where no note was heard (an extra
// sound, a note asked before the ask was there) the step's note as in v0.21. The note kept in keys[0] is the heard note
// plus the sound's octave, the step's own scale as before.
enum { HEARD_RING = 16, HEARD_YOUNG = 400, HEARD_FAR = 36, KH_SETTLE = 64 };
static volatile u32 heard_head;                           // begins heard so far
static volatile u32 heard_seq[HEARD_RING];                // that begin's number (1..), 0: none yet
static volatile u32 heard_at[HEARD_RING];                 // render_tick when it was heard
static volatile u8 heard_key[HEARD_RING];                 // its note, 0..127
static u32 heard_taken[HEARD_RING];                       // the number of the begin a voice took there (audio thread)
static volatile u32 render_tick;                          // illusions_render's calls (a clock that runs while voices sound)
static int heard_oct[SLOTS];                              // each slot's sound's own octave, semitones (a multiple of 12)
static volatile u8 lit_vel[SLOTS][8];                     // v0.23: each voice's velocity + 1 while its key is down (the vel pages' bar)
static volatile u32 vel_lo, vel_hi, vel_notes, vel_reset = 1;
static u32 vel_said_at, vel_said_notes;                   // v0.23: the frame's last velocity log line   // v0.23: the lowest / highest velocity since the last log line
static volatile u8 lit_note[SLOTS][8];                    // v0.22: each voice's note + 1 while its key is down (the page's keyboard)

extern "C" void illusions_note(const Op1fNote* e) OP1F_NAMED("illusions_note");
extern "C" void illusions_note(const Op1fNote* e) {       // any thread, the audio thread too: a few stores, no wait, no line
    if (!e || e->bytes < 24u || e->what != (u32)OP1F_NOTE_BEGINS || e->host != 0u || e->note > 127u) return;
    const u32 n = heard_head + 1u, i = n & (u32)(HEARD_RING - 1);
    heard_seq[i] = 0u; heard_key[i] = (u8)e->note; heard_at[i] = render_tick; heard_seq[i] = n; heard_head = n;
}
// The heard note for a voice at step note `sn`: of the young begins not taken (any: taken or not; and the voice's own,
// `own`), the one whose note plus the sound's octave is nearest sn (the newer on a tie), within HEARD_FAR semitones; its
// ring index, or -1.
static int heard_pick(int sn, u32 slot, u32 own, int any, int* dist) {
    const u32 head = heard_head, tick = render_tick;
    int best = -1, bd = HEARD_FAR + 1; u32 bs = 0;
    for (u32 k = 0; k < (u32)HEARD_RING; ++k) {
        const u32 s = heard_seq[k];
        if (!s || head - s >= (u32)HEARD_RING) continue;
        if (s != own && ((!any && heard_taken[k] == s) || tick - heard_at[k] > (u32)HEARD_YOUNG)) continue;
        int d = sn - heard_oct[slot] - (int)heard_key[k]; if (d < 0) d = -d;
        if (d < bd || (d == bd && s > bs)) { bd = d; best = (int)k; bs = s; }
    }
    if (dist) *dist = bd;
    return best;
}
static inline u32 heard_note_of(u32 slot, int k) { return (u32)il_clamp((int)heard_key[k] + heard_oct[slot], 0, 127); }
// At a voice's note-on (begin) or each block after it: the note it keeps (keys[0] = note + 1). 0 / 1.
static void heard_track(IlVoice* v, u32 slot, il_u32 step, int sn, int begin) {   // sn: il_note_of(step)
    if (begin) {
        v->keys[0] = (il_u32)sn + 1u; v->kh[0] = 0; v->kh[1] = KH_SETTLE; v->kh[2] = step;
        const int k = heard_pick(sn, slot, 0u, 0, 0);
        if (k >= 0) { const u32 s = heard_seq[k]; heard_taken[k] = s; v->kh[0] = s; v->keys[0] = heard_note_of(slot, k) + 1u; }
        return;
    }
    if (!v->kh[1]) return;
    if (step != v->kh[2]) { v->kh[2] = step; --v->kh[1]; return; }   // still gliding (or bent, or an LFO on the pitch)
    v->kh[1] = 0;                                         // stands still: looked at once, then kept
    if (!v->kh[0]) return;
    int i = (int)(v->kh[0] & (u32)(HEARD_RING - 1));
    if (heard_seq[i] != v->kh[0]) return;                 // its begin already written over: kept as it is
    {   // the sound's own octave: the step an octave or more from the heard note, within a semitone (a bend left aside)
        const int d = sn - (int)heard_key[i]; int o = 0;
        while (d - o > 6) o += 12;
        while (d - o < -6) o -= 12;
        if (d - o <= 1 && d - o >= -1) heard_oct[slot] = o;
    }
    int dn = sn - (int)heard_note_of(slot, i); if (dn < 0) dn = -dn;
    if (dn != 0) {                                        // a chord mixed up: the heard note the step stands on (taken by
        int dk = 0; const int k = heard_pick(sn, slot, v->kh[0], 1, &dk);   // another voice or not: that one looks again too)
        if (k >= 0 && k != i && dk == 0) { heard_taken[k] = heard_seq[k]; v->kh[0] = heard_seq[k]; i = k; }
    }
    const il_u32 kept = heard_note_of(slot, i) + 1u;
    if (v->keys[0] != kept) { v->keys[0] = kept; v->keys[1] = 0; }
}

extern "C" void illusions_render(const Op1fVoiceBlock* now) OP1F_NAMED("illusions_render");
#ifdef __bfin__                                            // v0.50: illusions_filt_bfin.h
struct IlOut { int* out; int n, q, lim; };
struct IlWidth { int* out; int n, ql, qr, ll, lr; };
extern "C" void il_out_m(const IlOut* o); extern "C" void il_width_m(const IlWidth* o);
#endif
// v0.24 (Krikor) the return at key-up: a 16-bit place a page (vel[3] / vel[4]), IL_RET_INC[time] further each block after
// the key is let go; 65535 is the end (taken as 65536: the whole way). A time turned to 0 during a return stops it there.
// v0.50: each voice's last step and its note: the search runs only when the step moves (a glide, a bend, an LFO)
static il_u32 note_step[8]; static int note_is[8];
static inline int note_kept(u32 voice, il_u32 step) {
    if (note_step[voice] != step) { note_step[voice] = step; note_is[voice] = il_note_of(step); }
    return note_is[voice];
}
static inline il_u32 ret_step(il_u32 place, int r) {
    if (r <= 0) return place;
    place += IL_RET_INC[r > 127 ? 127 : r];
    return place > 65535u ? 65535u : place;
}
static inline il_u32 ret_f(il_u32 place) { return place >= 65535u ? 65536u : place; }
static inline int ret_off(int o, il_u32 f) {               // the offset o x (1 - f), rounded (f 0: o, f 65536: 0)
    if (!f) return o;
    const int k = (int)(65536u - f);
    return o >= 0 ? (o * k + 32768) >> 16 : -((-o * k + 32768) >> 16);
}
static inline il_u32 vel_share(const IlVoice* v) {           // vel mix on (vel[1] != 0): layer 2's share now, Q16; returning
    const int s0 = (int)v->vel[1] - 1;                       // s0 -> 1 - s0 (in 32 bits: the unit links no 64-bit multiply)
    const il_u32 f = ret_f(v->vel[3] & 0xffffu);
    return f ? (il_u32)(s0 + ((((65536 - 2 * s0) >> 1) * (int)(f >> 1)) >> 14)) : (il_u32)s0;
}
static inline int vel_off(const IlVoice* v, u32 mod) {       // vel det (0) / vel mod (1): the offset now
    const int o = mod ? (int)v->vel[2] >> 16 : (int)(short)(v->vel[2] & 0xffffu);
    return o ? ret_off(o, ret_f(mod ? v->vel[4] : v->vel[3] >> 16)) : 0;
}
// v0.23 VEL: a voice's velocity pages, worked out once at its note's start (nothing a sample, nothing a later block)
static void vel_latch(IlVoice* v, const int* more, u32 count, int velocity) {
    const int vel = il_clamp(velocity >> 24, 0, 127);      // MIDI's 0..127 in the top byte
    v->vel[0] = (il_u32)vel + 1u; v->vel[1] = v->vel[2] = v->vel[3] = v->vel[4] = 0u;   // v0.24: vel mix off, no offsets, places 0
    if (count < (u32)MORES_V23) return;                   // an older sound: no vel pages
    const int voff = count > (u32)M_VOFF ? il_clamp(more[M_VOFF], -VOFF_MOST, VOFF_MOST) : 0;   // v0.34
    if (more[vm(KP_MIX, VF_ON)]) {                        // layer 2's share (equal power, as keymap: the weights a block, v0.24)
        const il_u32 t = il_vel_t(vel, more[vm(KP_MIX, VF_SPLIT)], more[vm(KP_MIX, VF_XFADE)], voff);
        v->vel[1] = (more[vm(KP_MIX, VF_GREY)] ? 65536u - t : t) + 1u;   // the reverse way: layer 2 soft, layer 1 hard
    }
    int off[2] = {0, 0};
    for (u32 p = (u32)KP_DET; p <= (u32)KP_MOD; ++p) {
        if (!more[vm(p, VF_ON)]) continue;
        const int most = p == (u32)KP_DET ? VDET_MOST : VMOD_MOST, a = il_clamp(more[vm(p, VF_GREY)], -most, most);
        const int t = (int)il_vel_t(vel, more[vm(p, VF_SPLIT)], more[vm(p, VF_XFADE)], voff);
        off[p - (u32)KP_DET] = a >= 0 ? (a * t + 32768) >> 16 : -((-a * t + 32768) >> 16);   // a x t, rounded
    }
    v->vel[2] = ((il_u32)off[0] & 0xffffu) | ((il_u32)off[1] << 16);   // v0.24: vel det low 16 bits, vel mod high 16 (signed)
    if (vel_reset) { vel_lo = vel_hi = (u32)vel; vel_reset = 0; }   // the log's lowest / highest
    else { if ((u32)vel < vel_lo) vel_lo = (u32)vel; if ((u32)vel > vel_hi) vel_hi = (u32)vel; }
    vel_notes = vel_notes + 1u;
}

// v0.51: a slot's two layers as render plays them (their spans, PLAY MODE, crossfades; layer 2 resolved), worked out again
// only when a value they come from is another one: the values 0..29, the layers' lengths, pitches, gains. gen: a number of
// its own for each time, which what is kept from them (IlPre, il_run_u's args) is known by.
struct LayPrep { int key[MORES_V10]; u32 k2[5]; u32 gen; IlLayer lay[2]; int vol[2], tune[2]; u32 own2; };
static LayPrep lay_prep[SLOTS]; static u32 prep_gen; static IlPre voice_pre[8];
#ifdef __bfin__
static inline u32 words_differ(const int* a, const int* b, u32 n) {   // 0: the same n words
    u32 r;
    __asm__("I0 = %1; I1 = %2; %0 = 0; MNOP || R0 = [I0++] || R1 = [I1++];\n\tLSETUP (1f, 2f) LC0 = %3;\n1:\tR2 = R0 - R1 (NS) || R0 = [I0++] || R1 = [I1++];\n2:\t%0 = %0 | R2;"
            : "=&d"(r) : "a"(a), "a"(b), "a"(n) : "R0", "R1", "R2", "I0", "I1", "LC0", "LT0", "LB0", "ASTAT", "memory");
    return r;
}
#else
static inline u32 words_differ(const int* a, const int* b, u32 n) { u32 r = 0; for (u32 i = 0; i < n; ++i) r |= (u32)(a[i] ^ b[i]); return r; }
#endif
static const LayPrep* layers_of(u32 slot, const int* more, u32 count, u8* mem, IlVoice* v) {
    LayPrep* P = &lay_prep[slot];
    const u32 a0 = slot * 2u, f0 = mem ? lay_frames[a0] : 0u, f1 = mem ? lay_frames[a0 + 1u] : 0u;   // frames first: 0 while the frame function rewrites the layer
    const u32 sts = lay_st[a0] | lay_st[a0 + 1u] << 8 | lay_stereo[a0] << 16 | lay_stereo[a0 + 1u] << 24, nqs = lay_nq[a0] | lay_nq[a0 + 1u] << 16;   // (at most 99, 1, 32767)
    const u32 other = (P->gen == 0u) | (f0 ^ P->k2[0]) | (f1 ^ P->k2[1]) | (sts ^ P->k2[2]) | (nqs ^ P->k2[3]) | (count ^ P->k2[4]);
    if (count >= (u32)MORES_V10 && !other && !words_differ(more, P->key, (u32)MORES_V10)) return P;
    const u32 kept = count < (u32)MORES_V10 ? count : (u32)MORES_V10;   // (an older sound's fewer values: worked out each block)
    for (u32 i = 0; i < kept; ++i) P->key[i] = more[i];
    P->k2[0] = f0; P->k2[1] = f1; P->k2[2] = sts; P->k2[3] = nqs; P->k2[4] = count;
    if (++prep_gen == 0u) prep_gen = 1u;
    P->gen = prep_gen;
    more = P->key;                                        // what is kept is what was compared
    for (u32 l = 0; l < (u32)LAYERS; ++l) {
        const u32 at = a0 + l, frames = l ? f1 : f0;
        IlLayer* L = &P->lay[l];
        L->data = frames ? mem + at * (u32)REGION + (u32)HEAD : 0; L->frames = frames; L->stereo = lay_stereo[at]; L->st = lay_st[at];
        L->nq = lay_nq[at];                                   // v0.19
        spans_of(more, count, l, frames, L);
        const int v4 = count >= (u32)MORES_V5;                // v0.4's values (0 dB, 0 cents, FWD without them)
        L->mode = v4 ? mode_of(more[vi(l, V_MODE)]) : (u32)IL_FWD;
        L->fade = count >= (u32)MORES_V10 ? (u32)il_clamp(more[M_FADE + l], 0, 100) : 0u;   // v0.10
        P->vol[l] = v4 ? il_clamp(more[vi(l, V_VOL)], 0, 73) : 49;
        P->tune[l] = v4 ? il_clamp(more[vi(l, V_TUNE)], -1200, 1200) : 0;
    }
    P->own2 = P->lay[1].frames != 0;                      // v0.21: KEYS only with a layer 2 of its own
    if (P->lay[1].frames == 0)                            // layer 2 without a drop of its own: osc 2 plays the same wavesample
        il_copy(&P->lay[1], &P->lay[0], sizeof P->lay[0]);    // (v0.10: its loop, crossfade and PLAY MODE too; its own VOLUME, TUNE)
    for (u32 l = 0; l < (u32)LAYERS; ++l)                 // TRIG: from start to end, the loop left aside
        if (P->lay[l].mode == (u32)IL_TRIG) P->lay[l].loop_start = P->lay[l].loop_end = 0;   // (no longer chosen: v0.10)
    il_xf_of(&P->lay[0], v, 0); il_xf_of(&P->lay[1], v, 1);
    return P;
}

extern "C" void illusions_render(const Op1fVoiceBlock* now) {
    int* out = now->out;
    IlVoice* v = (IlVoice*)now->state;
    u8* mem = pool;
    if (now->bytes < (u32)BLOCK_LEVEL_9 || v == 0) { for (u32 k = 0; k < 2u * (u32)FRAMES; ++k) out[k] = 0; return; }
    
#ifndef IL_SAME_VOICES
    v->spare[5] = il_now(); il_vno = v->pan[0] & 7u;
#else
    il_vno = now->voice & 7u;
#endif
                                // v0.56: the note's character (illusions_voices.h)
    if (now->events & (u32)OP1F_VOICE_FRESH) { u32* w = (u32*)v; for (u32 i = 0; i < (u32)(sizeof(IlVoice) / 4); ++i) w[i] = 0; 
#ifndef IL_SAME_VOICES
        v->spare[5] = il_now(); il_vno = 0;
#endif
    }
    const u32 slot = now->slot & 7u;
    render_tick = render_tick + 1u;                       // v0.22
    const int* value = now->values;
    unsigned count = 0;
    const int* more = op1f_more_of_voice(now, &count);
    IlBlock b;
    const int sn = note_kept(now->voice & 7u, now->step);   // v0.50
    b.note1 = sn + 1;
    b.step = now->step; b.freq = value[P_FREQ]; b.res = value[P_RESO]; b.track = KEY_TRACK; b.mix = value[P_MIX];
    b.detune = value[P_DETUNE]; b.quiet = quiet[slot] ? 1 : 0;
    b.mod_amt = count > (u32)M_MODT ? il_clamp(more[M_MOD], 0, MOD_MOST) : 0; b.mod_type = count > (u32)M_MODT ? more[M_MODT] : 0;   // v0.18
    const LayPrep* const P = layers_of(slot, more, count, mem, v);   // v0.51
    const IlLayer* const lay = P->lay; const int own2 = (int)P->own2;
    b.ready = lay; b.gen = P->gen; 
#ifdef IL_SAME_VOICES
    b.pre = &voice_pre[now->voice & 7u];
#endif

    b.vol[0] = P->vol[0]; b.vol[1] = P->vol[1]; b.tune[0] = P->tune[0]; b.tune[1] = P->tune[1];
    if (now->events & (u32)OP1F_VOICE_BEGINS) {
        skin_notes[slot] = skin_notes[slot] + 1u;           // v0.14: the page's glow and screens
        {   // v0.17: AUTO PAN: the next place not held by a note still sounding on another voice (its release too), so a
            // chord with a long decay never shares a place; all 8 held: the next in turn
            u32 p = pan_next[slot];
            for (u32 k = 0; k < 8u; ++k, p = (p + 1u) & 7u) {
                const IlVoice* o = place_owner[slot][p];
                if (!o || o == v || !o->sounding || (o->pan[0] & 7u) != p) break;
#if !defined(IL_SAME_VOICES) && !defined(NO_GONE)
                if (v->spare[5] - o->spare[5] > (il_u32)IL_GONE) break;     // sounding when the OP-1 let it go: not any more
#endif
            }
            v->pan[0] = p; place_owner[slot][p] = v; pan_next[slot] = (p + 1u) & 7u;
#ifndef IL_SAME_VOICES
            il_vno = p;
#endif
        }
        il_begin(v, quiet[slot] ? 1 : 0, il_start_of(&lay[0]), il_start_of(&lay[1]));
        heard_track(v, slot, now->step, sn, 1); v->keys[1] = 0;   // v0.21 KEYS: the note's place, latched (v0.22: the note heard)
        vel_latch(v, more, count, now->velocity);         // v0.23 VEL: at the note's start only
        v->dir[0] = il_dir_of(&lay[0]); v->dir[1] = il_dir_of(&lay[1]);
    }
    else if (v->sounding) heard_track(v, slot, now->step, sn, 0);   // v0.22: looked at again once the glide is over
    if ((now->events & (u32)OP1F_VOICE_ENDS) && v->vel[0]) v->vel[0] |= 0x100u;   // v0.24: the key let go (after a begin in the
                                                          // same block: a note shorter than a block, let go at once)
    if (now->events & (u32)(OP1F_VOICE_ENDS | OP1F_VOICE_FRESH) && !((now->events & (u32)OP1F_VOICE_BEGINS) && !(now->events & (u32)OP1F_VOICE_ENDS)))
        { lit_note[slot][now->voice & 7u] = 0; lit_vel[slot][now->voice & 7u] = 0; }   // v0.22: the page's lit keys (a key let go, a voice handed over); v0.23 its velocity
    else if (now->events & (u32)OP1F_VOICE_BEGINS) { lit_note[slot][now->voice & 7u] = (u8)v->keys[0]; lit_vel[slot][now->voice & 7u] = (u8)v->vel[0]; }
    else if (lit_note[slot][now->voice & 7u] && (u8)v->keys[0] != lit_note[slot][now->voice & 7u]) lit_note[slot][now->voice & 7u] = (u8)v->keys[0];
    b.kcut[0] = b.kcut[1] = b.kmcut = 0; b.oct[0] = b.oct[1] = 0;   // v0.21 KEYS (off: v0.20 to the bit)
    if (own2 && count > (u32)M_KMOD && more[M_KEYS]) {
        if (!v->keys[0]) v->keys[0] = (il_u32)sn + 1u;   // a voice handed over mid-note
        il_keys_of(v, (int)v->keys[0] - 1, more[M_SPLIT], more[M_XFADE], more[M_XOFF], more[M_KMOD]);
        b.kcut[0] = 32768 - (int)v->keys[2]; b.kcut[1] = 32768 - (int)v->keys[3]; b.kmcut = 32768 - (int)v->keys[4];
        b.oct[0] = il_clamp(more[M_OCT1], -OCT_MOST, OCT_MOST); b.oct[1] = il_clamp(more[M_OCT2], -OCT_MOST, OCT_MOST);
    }
    if (v->vel[0]) {                                      // v0.23 VEL: what the note's start worked out (all off: v0.22 to the bit)
        if ((v->vel[0] & 0x100u) && count >= (u32)MORES) {   // v0.24: key let go: each page's return moves on by its time
            const il_u32 p3 = v->vel[3];
            v->vel[3] = ret_step(p3 & 0xffffu, more[vm(KP_MIX, VF_RET)]) | (ret_step(p3 >> 16, more[vm(KP_DET, VF_RET)]) << 16);
            v->vel[4] = ret_step(v->vel[4], more[vm(KP_MOD, VF_RET)]);
        }
        if (own2 && v->vel[1]) {                          // vel mix, times keymap's weights (as keymap: layer 2 of its own only)
            const il_u32 s = vel_share(v), w[2] = {(il_u32)il_qsin(65536u - s), (il_u32)il_qsin(s)};
            for (u32 l = 0; l < 2u; ++l) b.kcut[l] = 32768 - (int)(((u32)(32768 - b.kcut[l]) * w[l]) >> 15);
        }
        if (v->vel[2]) {
            const int od = vel_off(v, 0u), oo = vel_off(v, 1u);
            if (od) b.detune = il_clamp(b.detune + od, 0, 99);              // vel det: OSC2 DETUNE
            if (oo) b.mod_amt = il_clamp(b.mod_amt + oo, 0, MOD_MOST);      // vel mod: the modulation's amount
        }
    }
    // v0.51: -76 dB of full scale after OUTPUT's gain (10^(-76 / 20) x 2^31 / the gain), an OUTPUT dB a word
    static const int LOW_LIM[OUT_DB_MOST + 1] = {340353, 303590, 270591, 240691, 214606, 191495, 170509, 152060, 135506, 120679, 107568, 95958, 85505, 76162, 67911, 60507, 53950, 48085, 42858, 38181, 34035, 30337, 27033, 24095, 21476};
    b.low_lim = LOW_LIM[count > (u32)M_OUT ? il_clamp(more[M_OUT], 0, OUT_DB_MOST) : 0];
#ifdef IL_NO_LOW                                           // (the proofs against v0.50: its rest alone)
    b.low_lim = 0;
#endif
#ifndef IL_SAME_VOICES
    b.pre = &voice_pre[il_vno];                             // kept by character: its coefficients are the character's
#endif
    il_render(v, &b, out, FRAMES);
    {   // v0.15 (Krikor): OUTPUT, 0..+24 dB after the coupling capacitor, held at full scale (a hard limit, no soft knee)
        // (the same left and right as il_render's mono: out[2k] == out[2k + 1] when no layer is stereo)
        // 256 x 10^(dB / 20); the limit: the most |x| whose (x >> 8) x gain stays within 2^31 - 1 (a multiple of 256)
        static const int OUT_Q8[OUT_DB_MOST + 1] = {256, 287, 322, 362, 406, 455, 511, 573, 643, 722, 810, 908, 1019, 1144, 1283, 1440, 1615, 1812, 2033, 2282, 2560, 2872, 3223, 3616, 4057};
        const int db = count > (u32)M_OUT ? il_clamp(more[M_OUT], 0, OUT_DB_MOST) : 0;
        const int w = count > (u32)M_PAN ? il_clamp(more[M_PAN], 0, PAN_MOST) : 0;   // v0.17: AUTO PAN
        const int st = (lay[0].stereo && lay[0].frames) || (lay[1].stereo && lay[1].frames);
        // v0.55: the voice's own gain, after the filter, in OUTPUT's (its gain and limit kept a voice, worked out again when OUTPUT moves)
        static int vg_key[8], vg_q[8], vg_lim[8];
        if (vg_key[il_vno] != db + 1) { const il_u32 vq = il_vscale((il_u32)OUT_Q8[db]); vg_q[il_vno] = (int)vq; vg_lim[il_vno] = vq > 256u ? (int)(il_udiv(0x7fffffffu, vq) << 8) : 0x7fffff00; vg_key[il_vno] = db + 1; }
        const int vq = vg_q[il_vno], any = vq != 256;
        if (any && st) {                                   // held first (min / max, no branch), then x >> 8 times the gain
            const int q = vq, lim = vg_lim[il_vno];
            for (u32 k = 0; k < 2u * (u32)FRAMES; ++k) { int x = out[k]; x = x > lim ? lim : x; x = x < -lim ? -lim : x; out[k] = (x >> 8) * q; }
        } else if (any && !w) {                            // mono: both sides the same
            const int q = vq, lim = vg_lim[il_vno];
#ifdef __bfin__
            const IlOut o = {out, FRAMES, q, lim}; il_out_m(&o);   // v0.50: by hand (illusions_filt_bfin.h), the loop below
#else
            for (u32 k = 0; k < 2u * (u32)FRAMES; k += 2u) {
                int x = out[k]; x = x > lim ? lim : x; x = x < -lim ? -lim : x; x = (x >> 8) * q; out[k] = x; out[k + 1] = x;
            }
#endif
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
                const il_u32 ql = il_vscale((il_u32)((OUT_Q8[db] * gl + 8192) >> 14)), qr = il_vscale((il_u32)((OUT_Q8[db] * gr + 8192) >> 14));
                v->pan[2] = ql; v->pan[3] = qr;
                v->pan[4] = ql > 256u ? il_udiv(0x7fffffffu, ql) << 8 : 0x7fffff00u;   // a gain under 1 needs no hold
                v->pan[5] = qr > 256u ? il_udiv(0x7fffffffu, qr) << 8 : 0x7fffff00u;
                v->pan[1] = key;
            }
            const int ql = (int)v->pan[2], qr = (int)v->pan[3], ll = (int)v->pan[4], lr = (int)v->pan[5];
#ifdef __bfin__
            const IlWidth o = {out, FRAMES, ql, qr, ll, lr}; il_width_m(&o);   // v0.50: by hand, the loop below
#else
            for (u32 k = 0; k < 2u * (u32)FRAMES; k += 2u) {
                const int x = out[k];
                int a = x > ll ? ll : x; a = a < -ll ? -ll : a;
                int c = x > lr ? lr : x; c = c < -lr ? -lr : c;
                out[k] = (a >> 8) * ql; out[k + 1] = (c >> 8) * qr;
            }
#endif
        }
    }
    if (v->sounding && (lay[0].frames || lay[1].frames)) skin_sounding[slot] = skin_sounding[slot] + 1u;   // v0.14: the page's crystal
}

// ---------------------------------------------------------------- the page's shared words (input -> frame)
// v0.33 (Krikor, 2026-12-23, rework 4 of graphics/menus, ONE_CLICK_MENU_RULE.md "Illusions v1"): MAIN carries only what is
// played; three areas hold the rest. shift + blue click: SAMPLING (one page), shift + ochre click: EDIT WS (EDIT, SOUND:
// the drop layer), shift + grey click: EDIT MAP (KEYMAP, VEL); inside, the same shift + click goes back to MAIN and the
// colour's click alone turns the pages. Red opens nothing: on every page a red click picks the drop layer and shift + red
// click, twice, erases it. The input function is in Blackfin assembly on the unit (illusions_keys.h, Krikor: the
// interface as important as the audio thread); il_input_c below is its C, the reference it is proved against.
static volatile u32 shown_where IL_SYM("shown_where") = 8, shown_how;
enum { VIEW_NONE = 0, VIEW_SAMPLING = 1, VIEW_EDIT = 2, VIEW_SOUND = 3, VIEW_KEYMAP = 4, VIEW_VEL = 5, VIEWS = 6 };
// EDIT's knobs (the drop layer): blue START, ochre END, grey LOOP START, red LOOP END
static u32 field_of(u32 knob) { return knob == 0u ? (u32)F_START : knob == 1u ? (u32)F_END : knob == 2u ? (u32)F_LSTART : (u32)F_LEND; }
static volatile int loop_view IL_SYM("view");             // the page up (VIEW_)
static volatile int turned[4] IL_SYM("turned"), turned_fine[4] IL_SYM("turned_fine");   // the areas' knob turns, without and with shift
static int turned_used[4], turned_fine_used[4];
static volatile int turned_shift[4] IL_SYM("turned_shift");   // MAIN with shift: MOD amount, MOD TYPE, WIDTH, OUTPUT
static int turned_shift_used[4];
static volatile u32 turns_seen IL_SYM("turns_seen"), turns_shift_seen IL_SYM("turns_shift_seen");   // v0.5: ochre / grey / red turns on MAIN, and with shift (the log)
#define IL_BUILD "v0.56"   // this build's own number, in the log: the same as the recipe's "version" (the build script stops if not)
static volatile u32 zoom_knob IL_SYM("zoom_knob") = 4;   // the knob last turned on this page, with or without shift (v0.46; EDIT: its point zoomed while shift is held), 4: none (a new page)
// the clicks the frame acts on, counted (a click is one more)
enum { UC_ERASE = 0, UC_LOOP = 1, UC_KEYS = 2, UC_KMOD = 3, UC_VMIX = 4, UI_CLICKS = 5 };
static volatile u32 ui_clicks[UI_CLICKS] IL_SYM("ui_clicks");
static u32 ui_clicks_used[UI_CLICKS];
#define erase_clicks ui_clicks[UC_ERASE]                  // shift + red click, any page
static volatile u32 drop_asked IL_SYM("drop_asked");      // Drop: 1 + the layer asked, by the input function; 0 none
static volatile int drop_ticket IL_SYM("drop_ticket"), drop_refused IL_SYM("drop_refused");   // the ticket of the drop under way; the last refusal
static volatile u32 drop_slot IL_SYM("drop_slot"), drop_layer IL_SYM("drop_layer");
static volatile u32 drop_target IL_SYM("drop_target");    // the layer the next Drop fills (0 / 1): a red click switches it (v0.33)
static volatile u32 took_down IL_SYM("took_down");        // the keys whose down the page took (bit: key - 54, bit 8: Drop)
// v0.3: what the frame function needs to log a drop and to give up on one that never ends. The input function writes
// them, the frame function reads them (single words).
static volatile u32 drop_down_at IL_SYM("drop_down_at"), drop_asked_at IL_SYM("drop_asked_at");   // frame_count when Drop went down / when the unit was asked
static volatile u32 drop_asks IL_SYM("drop_asks");        // Drop ups that asked the unit (the frame logs each)
static volatile int drop_ask_answer IL_SYM("drop_answer");   // the unit's answer to the last ask (a ticket, or why not)
static volatile u32 frame_now IL_SYM("frame_now");        // the frame count, as the input function reads it
// v0.42 (Krikor, PLAN_v042 rounds 2-5): sampling from DROP (the start), EXT (whatever the unit's input menu picks) or MASTER
// (what is heard, after the master effect). On SAMPLING a grey click turns the source DROP -> EXT -> MASTER; leaving
// SAMPLING puts it back on DROP. With EXT or MASTER on SAMPLING, holding a key records into the drop layer until the key
// is released, as the OP-1's sampler; the import runs while it records (a ring of RING samples), then the layer is as after
// a Drop. The held key plays no note (Claude's proposal, round 1 P3). Shared words, single words each:
//   rec_source  REC_: the input function (grey click); the frame puts it back to DROP off SAMPLING when nothing records
//   rec_state   0 idle; 1 recording (the input function, the key's down); 2 stopping (the key's up; the stage when the
//               ring is full; the frame when the layer's region is full); 0 again by the frame once the import is done
//   rec_wr      samples the stage put in the ring; rec_rd those the frame took (both set to 0 by the input function at
//               the start, when neither the stage nor the frame touches them)
//   rec_peak    the stage's largest |sample| since the frame last took it (the meter); rec_fold the STEREO CUT (frame)
//   rec_taken   the musical keys whose down was taken (bit key - 13, two words), so that only their ups are taken
//   importing   1 while the frame imports a Drop (the input function starts no recording then)
enum { REC_DROP = 0, REC_EXT = 1, REC_MASTER = 2, REC_SOURCES = 3, REC_IDLE = 0, REC_ON = 1, REC_STOP = 2,
       RING = 16384, RING_BYTES = RING * 2, KEY_LOW = 13, KEY_HIGH = 53, KEY_SHIFT = 38 };
// v0.43 (Krikor, PLAN_v042 round 6): only the 24 note keys record, by their numbers in the unit's logs (IllusionsDrums
// v0.8d on): F G A B 39-42, C D E F 28-31, G A B C D E 48-53; F# G# A# 13-15, C# 32, D# F# G# A# C# D# 22-27. Bit k of the
// two words: key number k (0..63).
static const u32 NOTE_KEYS[2] IL_SYM("note_keys") = {0xffc0e000u, 0x003f0781u};
static inline int note_key(u32 k) { return k < 64u && ((NOTE_KEYS[k >> 5] >> (k & 31u)) & 1u); }
static volatile u32 rec_source IL_SYM("rec_source"), rec_state IL_SYM("rec_state"), rec_key IL_SYM("rec_key");
static volatile u32 rec_slot IL_SYM("rec_slot"), rec_layer IL_SYM("rec_layer"), rec_wr IL_SYM("rec_wr"), rec_rd IL_SYM("rec_rd");
static volatile u32 rec_over IL_SYM("rec_over"), rec_peak IL_SYM("rec_peak"), rec_fold IL_SYM("rec_fold"), rec_starts IL_SYM("rec_starts");
static volatile u32 rec_taken[2] IL_SYM("rec_taken"), importing IL_SYM("importing");
static short* volatile rec_ring IL_SYM("rec_ring");       // the ring, in the working memory past the 16 layers (the frame sets it)
static short rec_scratch[64] IL_SYM("rec_scratch");       // where the stage's assembly writes a block it does not keep
static int meter_db = -60;                                 // v0.42: the meter, dB of full scale, -60..0 (the frame)

extern "C" void illusions_shown(unsigned where, unsigned how) OP1F_NAMED("illusions_shown");
extern "C" void illusions_shown(unsigned where, unsigned how) {
    shown_where = how ? where : 8u;
    shown_how = how;
    if (!how) loop_view = 0;
}

// What a click does, [knob][shift][page]: 0 not ours (the unit's); 0x10 | p: page p (a new page: no zoom); 0x20 | i:
// ui_clicks[i] one more; 0x30: the drop layer 1 <> 2; 0x40: v0.42, the sampling source DROP -> EXT -> MASTER (not while a
// recording is under way). (v0.33b, Krikor: FADE moved to SOUND's grey knob; EDIT's grey click free.)
//                                       MAIN  SAMPL EDIT  SOUND KEYM  VEL
static const u8 IL_ACT[48] IL_SYM("act") = {
    /* blue          */                   0,    0,    0x21, 0x21, 0x22, 0x24,
    /* shift + blue  */                   0x11, 0x10, 0,    0,    0,    0,
    /* ochre         */                   0,    0,    0x13, 0x12, 0x23, 0,
    /* shift + ochre */                   0x12, 0,    0x10, 0x10, 0,    0,
    /* grey          */                   0,    0x40, 0,    0,    0x15, 0x14,
    /* shift + grey  */                   0x14, 0,    0,    0,    0x10, 0x10,
    /* red           */                   0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
    /* shift + red   */                   0x20, 0x20, 0x20, 0x20, 0x20, 0x20};

extern "C" int illusions_input(const Op1fInput* e) OP1F_NAMED("illusions_input");
static inline int il_input_c(const Op1fInput* e) {
    const u32 where = shown_where;
    if (e->bytes < (u32)INPUT_LEVEL_4) return 0;
    if (note_key(e->key)) {                                           // v0.42: a note key (v0.43: the 24 only)
        const u32 b = e->key - (u32)KEY_LOW, w = b >> 5, bit = 1u << (b & 31u);
        if (e->what == (u32)OP1F_UP) {                                // only the ups of the downs taken (any page, the page gone too)
            if (!(rec_taken[w] & bit)) return 0;
            rec_taken[w] = rec_taken[w] & ~bit;
            if (rec_state == (u32)REC_ON && e->key == rec_key) rec_state = REC_STOP;   // the key released: the recording ends
            return 1;
        }
        if (e->what != (u32)OP1F_DOWN && e->what != (u32)OP1F_DOWN_SHIFT) return 0;
        if (!e->mine || where >= (u32)SLOTS) return 0;
        if (rec_state != (u32)REC_IDLE) { rec_taken[w] = rec_taken[w] | bit; return 1; }   // under way: taken, ignored
        if (loop_view != VIEW_SAMPLING || rec_source == (u32)REC_DROP || drop_ticket || drop_asked || importing || !rec_ring) return 0;
        rec_slot = where; rec_layer = drop_target & 1u; rec_key = e->key; rec_wr = 0; rec_rd = 0; rec_over = 0;
        quiet[where] = 1;                                             // as a Drop: the sound's voices fade, the layer is rewritten
        rec_starts = rec_starts + 1u;
        rec_taken[w] = rec_taken[w] | bit;
        rec_state = REC_ON;                                           // last: the stage records from its next block
        return 1;
    }
    if (!e->mine || where >= (u32)SLOTS) return 0;
    if (e->what == (u32)OP1F_TURN) {
        if (e->key > 3u) return 0;
        if (loop_view == VIEW_NONE) {                                 // MAIN: the unit's knobs; with shift the pack's
            if (e->key) { turns_seen = turns_seen + 1u; if (e->shift) turns_shift_seen = turns_shift_seen + 1u; }   // v0.5: for the log
            if (!e->shift) return 0;
            turned_shift[e->key] += e->turn;
            return 1;
        }
        zoom_knob = e->key;                                           // v0.46 (Krikor): the knob last turned, with or without shift: shift held in EDIT zooms on its point at once
        if (e->shift) turned_fine[e->key] += e->turn;                 // shift: fine (EDIT: a frame a step, zoomed)
        else turned[e->key] += e->turn;
        return 1;
    }
    const int down = e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT;
    if (e->key == (u32)KEY_DROP) {
        if (down) {
            if (drop_ticket || drop_asked || rec_state) return 1;     // one drop at a time (v0.42: none while recording)
            drop_slot = where; drop_layer = drop_target & 1u;         // the layer the red click chose (shift: no matter)
            drop_down_at = frame_now;
            quiet[where] = 1;                                         // fade the sound's voices before the unit writes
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
        const u32 k = e->key - (u32)CLICK_BLUE, bit = 1u << k;
        if (e->what == (u32)OP1F_UP) { if (!(took_down & bit)) return 0; took_down = took_down & ~bit; return 1; }
        if (!down) return 0;
        const u32 shifted = e->shift || e->what == (u32)OP1F_DOWN_SHIFT ? 1u : 0u, view = (u32)loop_view;
        const u32 a = IL_ACT[(k * 2u + shifted) * (u32)VIEWS + view];
        if (!a) return 0;
        if (a < 0x20u) { if ((a & 15u) != view) { loop_view = (int)(a & 15u); zoom_knob = 4; } }
        else if (a < 0x30u) ui_clicks[a & 15u] = ui_clicks[a & 15u] + 1u;
        else if (a < 0x40u) drop_target = drop_target ^ 1u;
        else if (rec_state == (u32)REC_IDLE) rec_source = rec_source + 1u >= (u32)REC_SOURCES ? 0u : rec_source + 1u;
        took_down = took_down | bit;
        return 1;
    }
    return 0;
}
#include "illusions_keys.h"                                // v0.33: the input function in Blackfin assembly on the unit
// ---------------------------------------------------------------- v0.42: the listening stage (audio thread)
// One stage at master_out that listens (its writes are dropped by the base; it keeps nothing of the unit's sound). Idle
// (source DROP): it returns at once. With EXT or MASTER (SAMPLING open, or a recording under way): each block's largest
// |sample| for the meter, and while recording the block into the ring, folded by STEREO CUT as a Drop's clip is
// (L + R) / 2, L or R, at 16 bits, 44,100 a second. MASTER: the block the base hands the stage. EXT: the block where OS
// 1.7.3 keeps the input the unit's input screen picks (from the pack loopback, as korggu.cpp and ringmod.cpp read it; not a
// document): 64 frames, L and R interleaved, Q1.31; its kind (0 mic, 1 line, 2 radio, 3 USB, 4 resampling) beside it.
// Krikor's rule: new audio code in Blackfin assembly: illusions_listen is il_listen_c by hand (illusions_rec_bfin.h,
// opt/rec42/test_rec42.cpp: the same words and the same ring, in the GNU Blackfin simulator).
#ifndef IL_INPUT_BLOCK                                    // a computer test points these at words of its own
#ifdef OP1F_HOST
static int il_host_input[2 * 64]; static volatile u32 il_host_kind;
#define IL_INPUT_BLOCK ((const int*)il_host_input)
#define IL_INPUT_KIND il_host_kind
#else
#define IL_INPUT_BLOCK ((const int*)0x119025a0u)
#define IL_INPUT_KIND (*(const volatile u32*)0x11902e48u)
#endif
#endif
enum { REC_FRAMES = 64, STAGE_LEVEL_6 = 36 };
static const int* volatile rec_in IL_SYM("rec_in") = IL_INPUT_BLOCK;   // EXT's block (a word, so the simulator's proof can point it)
static inline void il_listen_c(const Op1fBlock* now) {
    const u32 src = rec_source;
    if (!src) return;
    if (now->bytes < (u32)STAGE_LEVEL_6 || now->frames != (u32)REC_FRAMES) return;
    short* const ring = rec_ring;
    if (!ring) return;
    const int *l, *r; int step;
    if (src == (u32)REC_EXT) { l = rec_in; r = l + 1; step = 2; }
    else { l = now->left; r = now->right; step = 1; }
    const u32 fold = rec_fold, wr = rec_wr;
    short* d = rec_scratch; u32 keep = 0;
    if (rec_state == (u32)REC_ON) {
        if (wr - rec_rd > (u32)(RING - REC_FRAMES)) { rec_over = 1; rec_state = REC_STOP; }   // the frame fell behind: it stops here
        else { d = ring + (wr & (u32)(RING - 1)); keep = 1; }
    }
    int peak = (int)rec_peak;
    for (int i = 0; i < REC_FRAMES; ++i) {
        const int a = l[i * step] >> 16, c = r[i * step] >> 16;
        int v = (a + c) >> 1;
        if (fold == (u32)FOLD_L) v = a;
        if (fold == (u32)FOLD_R) v = c;
        d[i] = (short)v;
        const int m = v < 0 ? -v : v;
        if (m > peak) peak = m;
    }
    rec_peak = (u32)peak;
    if (keep) rec_wr = wr + (u32)REC_FRAMES;
}
extern "C" void illusions_listen(const Op1fBlock* now) OP1F_NAMED("illusions_listen");
#include "illusions_rec_bfin.h"                            // v0.42: the stage in Blackfin assembly on the unit
// ---------------------------------------------------------------- the frame function: layers, imports, files
static const char LOG_FILE[] = "op1f/illusions.cpp";
enum { HAVE_NONE = 0, HAVE_OWN = 1 };                    // v0.3: no SOURCE (another sound's sample) any more
struct Have { u32 kind, id, sound, dropped, done, valid, file; };   // v0.40: file 0 an old .ilm, 1 an ill_ .wav           // what a layer's region holds now (sound, dropped, done: 0)
static Have have[SLOTS * LAYERS];
enum { JOB_NONE = 0, JOB_LOAD = 1, JOB_FEED = 3, JOB_REC = 4 };   // v0.42: JOB_REC, the import of a recording from the ring
static struct {
    u32 kind, slot, layer, own;                           // own: from a drop here (saved as a file, its id set)
    u32 id, off, total;                                   // load: the file's id, bytes read, its size
    u32 file, folder, tries;                              // v0.40: the file's kind; the folder read; folders tried
    const short* src; u32 frames, stereo, pos, st, out;   // import: the clip, frames done, its rate, codes
    u32 src_stereo, fold;                                 // v0.5: the clip's channels; how a stereo clip is folded
    Have to;                                              // what the region will hold
} job;
static IlImp imp[2];
static u8 codes[2][CODES_FRAME];
static short folded[FEED_FRAME];                          // v0.5: a stereo clip's chunk as one channel
static u32 frame_count;                                   // v0.40: the drop id seed gone (numbers in drop order)
static u32 said_memory, said_files;
static char status[48];

static void say(const char* text) { u32 i = 0; for (; text[i] && i < sizeof status - 1u; ++i) status[i] = text[i]; status[i] = 0; }
static void hex4(char* out, u32 id) { static const char D[] = "0123456789abcdef"; for (int i = 0; i < 4; ++i) out[i] = D[(id >> (12 - 4 * i)) & 15u]; }
static void file_name(char* name, u32 id) { hex4(name, id); name[4] = '.'; name[5] = 'i'; name[6] = 'l'; name[7] = 'm'; name[8] = 0; }
static void put_u32(u8* p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }
static u32 get_u32(const u8* p) { return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24); }

// ---------------------------------------------------------------- v0.40: layer files (Krikor's scheme, PLAN_v040 rounds 6-11)
// Folders (the recipe's, all shown in disk mode): v0.41 (Krikor): 0 "illusions" (the old xxxx.ilm stay there, read only),
// 1 "illusions_2", 2 "illusionstemp" (v0.40 had illusions_2..illusions_7 and illusionstemp as 7). Files ill_NNNNN.wav (8-bit unsigned mono WAV at 1,000,000 / sample time
// Hz, the region's bytes as they are), numbered in drop / copy order, 1..65471 (0xffc0.. are the factory layers').
// A new file (drop, or a copy of a loaded sound's layer) is temporary, in illusionstemp; a save of its slot moves it into
// the first layer folder (0..1) holding fewer than 64 files under the same number; temporary files no slot uses are erased.
// v0.41: a number is never given twice: the last one given is kept in illusionstemp/temp_list.txt; illusions_2 holds a
// note, READ_ME_file_count.txt, with each layer folder's real count and how to see the files the disk mode does not show.
enum { FOLDER_OLD = 0, FOLDER_NOTE = 1, FOLDER_TEMP = 2, FOLDERS = 3, LAYER_FOLDERS = 2, SHOWN_MOST = 64, ILL_MOST = 65471, TEMPS_MOST = 128,
       NAMES_ROOM = 8192 };
static u32 fl_count[FOLDERS], ill_max, fl_scanned, temps[TEMPS_MOST], temps_n, fl_list_dirty, fl_note, fl_note_dirty;
static const char NOTE_NAME[] = "READ_ME_file_count.txt", LIST_NAME[] = "temp_list.txt", LAST_TAG[] = "last number given: ";
static void ill_name(char* name, u32 n) {                 // ill_NNNNN.wav (no division on the unit)
    static const u32 P10[5] = {10000u, 1000u, 100u, 10u, 1u};
    name[0] = 'i'; name[1] = 'l'; name[2] = 'l'; name[3] = '_';
    for (u32 k = 0; k < 5u; ++k) { u32 d = 0; while (n >= P10[k]) { n -= P10[k]; ++d; } name[4 + k] = (char)('0' + d); }
    name[9] = '.'; name[10] = 'w'; name[11] = 'a'; name[12] = 'v'; name[13] = 0;
}
static int ill_number(const char* t) {                     // the number of an ill_NNNNN.wav name, or -1
    if (t[0] != 'i' || t[1] != 'l' || t[2] != 'l' || t[3] != '_') return -1;
    u32 n = 0;
    for (u32 k = 4; k < 9u; ++k) { if (t[k] < '0' || t[k] > '9') return -1; n = n * 10u + (u32)(t[k] - '0'); }
    if (t[9] != '.' || t[10] != 'w' || t[11] != 'a' || t[12] != 'v' || t[13] != 0 || n == 0 || n > (u32)ILL_MOST) return -1;
    return (int)n;
}
static u32 wav_bytes(u32 frames) { return (u32)HEAD + frames + (frames & 1u); }   // a pad byte after an odd data chunk (RIFF)
static void wav_head(u8* r, u32 frames, u32 st) {          // the WAV header of a layer in place, its pad byte after the codes
    const u32 rate = il_udiv(1000000u, st), pad = frames & 1u;
    r[0] = 'R'; r[1] = 'I'; r[2] = 'F'; r[3] = 'F'; put_u32(r + 4, 36u + frames + pad);
    r[8] = 'W'; r[9] = 'A'; r[10] = 'V'; r[11] = 'E'; r[12] = 'f'; r[13] = 'm'; r[14] = 't'; r[15] = ' '; put_u32(r + 16, 16u);
    r[20] = 1; r[21] = 0; r[22] = 1; r[23] = 0; put_u32(r + 24, rate); put_u32(r + 28, rate); r[32] = 1; r[33] = 0; r[34] = 8; r[35] = 0;
    r[36] = 'd'; r[37] = 'a'; r[38] = 't'; r[39] = 'a'; put_u32(r + 40, frames);
    if (pad) r[(u32)HEAD + frames] = 128u;
}
static int wav_parse(const u8* r, u32 len, u32* frames, u32* st) {   // our own WAV layout only; 1 when it is one
    if (len < (u32)HEAD || r[0] != 'R' || r[1] != 'I' || r[2] != 'F' || r[3] != 'F' || r[8] != 'W' || r[9] != 'A' || r[10] != 'V' || r[11] != 'E') return 0;
    if (r[12] != 'f' || r[13] != 'm' || r[14] != 't' || r[15] != ' ' || get_u32(r + 16) != 16u || r[20] != 1 || r[21] != 0 || r[22] != 1 || r[23] != 0 || r[34] != 8) return 0;
    if (r[36] != 'd' || r[37] != 'a' || r[38] != 't' || r[39] != 'a') return 0;
    const u32 n = get_u32(r + 40), rate = get_u32(r + 24);
    if (n > (u32)CODES_MOST || (u32)HEAD + n > len) return 0;
    for (u32 t = 30; t <= 99u; ++t) if (il_udiv(1000000u, t) == rate) { *frames = n; *st = t; return 1; }
    return 0;
}
static int temps_has(u32 n) { for (u32 i = 0; i < temps_n; ++i) if (temps[i] == n) return 1; return 0; }
static void temps_add(u32 n) { if (!temps_has(n) && temps_n < (u32)TEMPS_MOST) { temps[temps_n++] = n; fl_list_dirty = 1; } }
static void temps_drop(u32 n) { for (u32 i = 0; i < temps_n; ++i) if (temps[i] == n) { temps[i] = temps[--temps_n]; fl_list_dirty = 1; return; } }
// A number no file of any folder has: the next after the highest seen, each folder asked (op1f_read with no room answers
// OP1F_NO_FILE for a free name). 0 when none is left.
static u32 ill_next(void) {
    for (u32 tries = 0; tries < 64u; ++tries) {
        const u32 n = ill_max + 1u;
        if (n > (u32)ILL_MOST) return 0;
        ill_max = n;
        char name[16]; ill_name(name, n); u8 probe[4]; u32 free = 1;
        for (u32 f = 0; f < (u32)FOLDERS && free; ++f) if (op1f_read(&op1f_card_illusions, f, name, probe, 0) != OP1F_NO_FILE) free = 0;
        if (free) { fl_list_dirty = 1; return n; }       // v0.41: kept in temp_list.txt, never given again
    }
    return 0;
}
static u32 layer_folder(void) {                           // the first layer folder showing fewer than 64 files, else the last
    for (u32 f = 0; f < (u32)LAYER_FOLDERS; ++f) if (fl_count[f] < (u32)SHOWN_MOST) return f;
    return (u32)LAYER_FOLDERS - 1u;
}
static u32 folder_try(u32 k) { return k == 0 ? (u32)FOLDER_TEMP : k - 1u; }   // where a .wav is looked for: temp first, then 0..1

// v0.50: the lowest and highest of n codes (1 or more), low | high << 8: four at a time by hand on the unit (il_minmax_m)
static inline u32 codes_span_c(const u8* d, u32 n) { u32 lo = 255, hi = 0; for (u32 i = 0; i < n; ++i) { const u32 c = d[i]; if (c < lo) lo = c; if (c > hi) hi = c; } return lo | (hi << 8); }
#ifdef __bfin__
extern "C" u32 il_minmax_m(const u8* d, u32 n);
#define codes_span(d, n) il_minmax_m(d, n)
#else
#define codes_span(d, n) codes_span_c(d, n)
#endif
static void layer_off(u32 at) { lay_frames[at] = 0; }
static void layer_on(u32 at, u32 frames, u32 stereo, u32 st) {
    {   // v0.19: the layer's peak (codes from 128, 1..128) and its gain to full scale as oscillator 2's modulation, once here
        const u8* d = pool + at * (u32)REGION + (u32)HEAD; const u32 n = frames * (stereo + 1u); u32 p = 1;
        if (n) { const u32 s = codes_span(d, n), lo = s & 255u, hi = s >> 8; if (hi > 128u) p = hi - 128u; if (lo < 128u && 128u - lo > p) p = 128u - lo; }   // v0.50
        const u32 q = il_udiv(32768u, p); lay_nq[at] = q > 32767u ? 32767u : q;
    }
    lay_stereo[at] = stereo; lay_st[at] = st; lay_frames[at] = frames; imports_done = imports_done + 1u;
}

// What a layer should hold: the file of its last drop (its id, a more value), or nothing.
static int want_of(u32 slot, u32 layer, Have* w) {
    int id = 0;
    int kind = 0;
    w->kind = HAVE_NONE; w->id = w->sound = w->dropped = w->done = w->file = 0; w->valid = 1;
    if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, slot, layer ? M_ID2 : M_ID1, &id) != 0) return 0;
    if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, slot, layer ? M_KIND2 : M_KIND1, &kind) != 0) kind = 0;
    if (id > 0) { w->kind = HAVE_OWN; w->id = (u32)id; w->file = kind ? 1u : 0u; }
    return 1;
}
static int same(const Have* a, const Have* b) {
    return a->valid && a->kind == b->kind && a->id == b->id && a->sound == b->sound && a->dropped == b->dropped && a->done == b->done && a->file == b->file;
}

// v0.37 (Krikor: old sounds found with a layer replaced by the last tape grab): the sound a drop lands in is noted by its two
// layers' file ids when its import starts; if the slot holds other ids when the import ends (another sound loaded meanwhile),
// the new file is kept but no sound is told of it (before: the sound loaded meanwhile got the new sample).
static int drop_ids[2];
static void start_import(u32 slot, u32 layer, const short* src, u32 frames, u32 stereo, u32 own, const Have* to) {
    job.kind = JOB_FEED; job.slot = slot; job.layer = layer; job.own = own; il_copy(&job.to, to, sizeof job.to);
    drop_ids[0] = drop_ids[1] = -1;
    op1f_more_get(&op1f_card_illusions, ASK_ENGINE, slot, M_ID1, &drop_ids[0]); op1f_more_get(&op1f_card_illusions, ASK_ENGINE, slot, M_ID2, &drop_ids[1]);
    job.src = src; job.frames = frames; job.pos = 0; job.out = 0;
    job.src_stereo = stereo ? 1u : 0u; job.stereo = 0;     // v0.5: every layer imported mono
    int st = 34, drive = 2, path = IL_PATH_MIC, fold = FOLD_MIX;   // RATE, the path, the drive and the fold as set now
    op1f_param_get(&op1f_card_illusions, ASK_ENGINE, slot, P_RATE, &st); st = (u32)rate_st((int)st);   // v0.15
    op1f_more_get(&op1f_card_illusions, ASK_ENGINE, slot, M_DRIVE, &drive);
    op1f_more_get(&op1f_card_illusions, ASK_ENGINE, slot, M_PATH, &path);
    op1f_more_get(&op1f_card_illusions, ASK_ENGINE, slot, M_FOLD, &fold);
    job.fold = (u32)il_clamp(fold, FOLD_MIX, FOLD_R);
    job.st = (u32)il_clamp(st, 30, 99);
    path = il_clamp(path, 0, IL_PATHS - 1); const int level = il_clamp(drive, -IL_KNOB_LEAST, IL_KNOB_MOST);
    il_imp_begin(&imp[0], path, level, (int)job.st); il_imp_begin(&imp[1], path, level, (int)job.st);
    op1f_log(3, LOG_FILE, __LINE__, "illusions: import on synth %u layer %u: path %s, drive %+d, %u us", slot + 1u, layer + 1u, path == IL_PATH_LINE ? "line" : path == IL_PATH_COMP ? "comp" : "mic", level, job.st);
    layer_off(slot * 2u + layer);
    say("import");
}

static void finish_import(void) {
    const u32 at = job.slot * 2u + job.layer, ch = job.stereo + 1u;
    u8* r = region(job.slot, job.layer);
    const u32 frames = ch == 2u ? job.out >> 1 : job.out;
    wav_head(r, frames, job.st);                          // v0.40: the region is the layer's WAV file
    Have h; il_copy(&h, &job.to, sizeof h);
    if (job.own) {                                        // a drop here: a new temporary file, the sound told
        // v0.40: the next number no folder has (v0.37's rule: never a name a file has), written into illusionstemp
        const u32 id = ill_next();
        char name[16]; ill_name(name, id);
        const u32 cur_at = job.layer ? (u32)M_ID2 : (u32)M_ID1;
        int now_ids[2] = {-2, -2};
        op1f_more_get(&op1f_card_illusions, ASK_ENGINE, job.slot, M_ID1, &now_ids[0]); op1f_more_get(&op1f_card_illusions, ASK_ENGINE, job.slot, M_ID2, &now_ids[1]);
        const int same_sound = now_ids[0] == drop_ids[0] && now_ids[1] == drop_ids[1];
        if (!id) {                                        // no number left: nothing written, the drop not kept
            op1f_log(2, LOG_FILE, __LINE__, "illusions: no free file number for the drop into synth %u layer %u: not kept", job.slot + 1u, job.layer + 1u);
            h.valid = 0; quiet[job.slot] = 0;
        } else {
            const int wrote = op1f_write(&op1f_card_illusions, FOLDER_TEMP, name, r, wav_bytes(frames));
            if (wrote != (int)wav_bytes(frames)) {
                op1f_log(2, LOG_FILE, __LINE__, "illusions: layer %u of synth %u not kept as a file (%d)", job.layer + 1u, job.slot + 1u, wrote);
            } else { temps_add(id); fl_count[FOLDER_TEMP] = fl_count[FOLDER_TEMP] + 1u; }
            if (same_sound) {
                op1f_more_set(&op1f_card_illusions, ASK_ENGINE, job.slot, cur_at, (int)id);
                op1f_more_set(&op1f_card_illusions, ASK_ENGINE, job.slot, job.layer ? (u32)M_KIND2 : (u32)M_KIND1, 1);
                h.kind = HAVE_OWN; h.id = id; h.file = 1; h.sound = h.dropped = h.done = 0; h.valid = 1;
                op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u layer %u: drop kept as illusionstemp/%s (temporary until the sound is saved), frame %u", job.slot + 1u, job.layer + 1u, name, frame_count);
            } else {                                      // another sound was loaded onto the slot during the import: left alone
                op1f_log(2, LOG_FILE, __LINE__, "illusions: synth %u got another sound during the drop: the drop kept as illusionstemp/%s (no sound uses it), the sound not changed", job.slot + 1u, name);
                h.valid = 0;
            }
            quiet[job.slot] = 0;
        }
    }
    il_copy(&have[at], &h, sizeof h);
    if (h.valid) layer_on(at, frames, job.stereo, job.st); else layer_off(at);   // v0.37: not kept or another sound: the region reloads
    op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u layer %u: %u frames mono at %u us%s", job.slot + 1u, job.layer + 1u, frames, job.st,
             !job.src_stereo ? "" : job.fold == (u32)FOLD_L ? ", from a stereo cut's L" : job.fold == (u32)FOLD_R ? ", from a stereo cut's R" : ", from a stereo cut's L + R");
    job.kind = JOB_NONE;
    say("");
}

// v0.20: a factory layer (illusions_presets.h) by its id, or 0.
static const IlPresetFile* preset_file(u32 id) {
    if (id < (u32)IL_PRESET_ID_LOW) return 0;
    for (u32 i = 0; i < (u32)IL_PRESET_FILE_COUNT; ++i) if (IL_PRESET_FILE[i].id == id && IL_PRESET_FILE[i].bytes) return &IL_PRESET_FILE[i];
    return 0;
}

static void step_rec(void);                                // v0.42 (below)
static void step_job(void) {
    if (job.kind == JOB_LOAD) {
        u8* r = region(job.slot, job.layer);
        const IlPresetFile* pf = preset_file(job.id);     // v0.20: a factory layer: from the pack, no file (v0.40: WAV bytes)
        const u32 at0 = (pf || job.file) ? 0u : (u32)ILM_AT;   // v0.40: an old .ilm lands 28 bytes in (its codes at HEAD)
        char name[16]; if (job.file) ill_name(name, job.id); else file_name(name, job.id);
        const u32 room = (u32)REGION - at0 - job.off, ask = room < (u32)OP1F_READ_PART_FRAME ? room : (u32)OP1F_READ_PART_FRAME;
        int got;
        if (pf) { const u32 left = job.off < pf->bytes ? pf->bytes - job.off : 0u, n = left < ask ? left : ask; il_copy(r + job.off, pf->data + job.off, (n + 3u) & ~3u); got = (int)n; }   // the table padded to whole words
        else {
            got = op1f_read_part(&op1f_card_illusions, job.folder, name, job.off, r + at0 + job.off, ask);
            while (got == OP1F_NO_FILE && job.file && job.off == 0 && job.tries + 1u < (u32)FOLDERS) {   // v0.40: the next folder
                job.tries = job.tries + 1u; job.folder = folder_try(job.tries);
                got = op1f_read_part(&op1f_card_illusions, job.folder, name, job.off, r + at0 + job.off, ask);
            }
        }
        if (got == OP1F_NOT_NOW) return;                  // the frame's allowance: next frame
        if (got > 0) { job.off += (u32)got; if ((u32)got == ask && job.off < (u32)REGION - at0) return; }
        const u32 at = job.slot * 2u + job.layer;
        il_copy(&have[at], &job.to, sizeof job.to);       // tried: not again until the wish changes
        if (got < 0) op1f_log(2, LOG_FILE, __LINE__, "illusions: layer file %s not read (%d)", name, got);
        u32 frames = 0, st = 0;
        if (at0 == 0u) {
            if (wav_parse(r, job.off, &frames, &st)) layer_on(at, frames, 0u, st);
            else if (job.off) op1f_log(2, LOG_FILE, __LINE__, "illusions: layer file %s is not a layer WAV of illusions", name);
        } else if (job.off >= (u32)ILM_HEAD && r[ILM_AT] == 'I' && r[ILM_AT + 1] == 'L' && r[ILM_AT + 2] == 'M' && r[ILM_AT + 3] == '1') {
            const u8* hd = r + (u32)ILM_AT;
            frames = get_u32(hd + 4); const u32 stereo = hd[8] ? 1u : 0u; st = hd[9];
            if (st >= 30u && st <= 99u && frames <= (u32)CODES_MOST && (u32)ILM_HEAD + frames * (stereo + 1u) <= job.off) {
                if (stereo) {                                 // v0.5: a stereo file of v0.3 / v0.4 played as mono, (L + R) / 2
                    u8* d = r + (u32)HEAD;
                    for (u32 i = 0; i < frames; ++i) d[i] = (u8)(((u32)d[2u * i] + (u32)d[2u * i + 1u] + 1u) >> 1);
                    op1f_log(3, LOG_FILE, __LINE__, "illusions: layer file %s is stereo: played as mono (L + R)", name);
                }
                wav_head(r, frames, st);                  // v0.40: the region as a WAV from here on (a copy writes it as it is)
                layer_on(at, frames, 0u, st);
            }
        }
        job.kind = JOB_NONE; say("");
        return;
    }
    if (job.kind == JOB_REC) { step_rec(); return; }      // v0.42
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

// v0.42: a recording: the ring's samples as they come, FEED_FRAME at most a frame, through the same sampling path as a
// Drop's clip (start_import's path, DRIVE, SAMPLE RATE; the stage folded it by STEREO CUT); when the recording has stopped
// and the ring is empty, the layer finished as a Drop's (a temporary file, the sound told). Stops it when the layer's region
// is full (CODES_MOST codes). A recording that took no sample (or gave no code) is not kept: the layer reloads what the sound had.
static u32 rec_most, rec_full, rec_said_starts, rec_loud;   // v0.45: rec_loud, the recording's largest |sample| (the log)            // the ring's fullest this recording; the region filled it
static int db_of(u32 p);                                    // v0.45 (below)
static void step_rec(void) {
    const u32 wr = rec_wr, rd = rec_rd, st = rec_state;   // st first: once it says stop, wr says all there is
    const u32 have_n = wr - rd;
    if (have_n > rec_most) rec_most = have_n;
    u32 take = have_n > (u32)FEED_FRAME ? (u32)FEED_FRAME : have_n;
    u8* r = region(job.slot, job.layer) + (u32)HEAD;
    if (take) {
        const short* ring = rec_ring;
        const u32 at = rd & (u32)(RING - 1), first = (u32)RING - at < take ? (u32)RING - at : take;
        for (u32 i = 0; i < first; ++i) folded[i] = ring[at + i];
        for (u32 i = first; i < take; ++i) folded[i] = ring[i - first];
        const int n = il_imp_feed(&imp[0], folded, 1, (int)take, codes[0]);
        for (int i = 0; i < n && job.out < (u32)CODES_MOST; ++i) r[job.out++] = codes[0][i];
        job.pos += take; job.frames = job.pos;
        rec_rd = rd + take;
        if (job.out >= (u32)CODES_MOST && rec_state == (u32)REC_ON) { rec_full = 1; rec_state = REC_STOP; }   // the region is full
    }
    if (st != (u32)REC_STOP || rec_rd != rec_wr) return;
    const u32 slot = job.slot, layer = job.layer;
    if (job.pos && job.out < (u32)CODES_MOST) { const int n = il_imp_finish(&imp[0], codes[0]); for (int i = 0; i < n && job.out < (u32)CODES_MOST; ++i) r[job.out++] = codes[0][i]; }
    const u32 t10 = il_udiv(job.pos, 4410u);
    { const u32 p = rec_peak; if (p > rec_loud) rec_loud = p; }   // the last blocks
    op1f_log(3, LOG_FILE, __LINE__, "illusions: recording into synth %u layer %u ended: %u samples (%u.%u s), %u codes; its level at most %u of 32767 (%d dB, 0 = full scale, -60 = silence or under); the ring held %u of %u at most%s%s",
             slot + 1u, layer + 1u, job.pos, il_udiv(t10, 10u), t10 - 10u * il_udiv(t10, 10u), job.out, rec_loud, db_of(rec_loud), rec_most, (u32)RING,
             rec_over ? "; the import fell behind and the ring filled: stopped there" : "", rec_full ? "; the layer's region is full: stopped there" : "");
    if (job.pos == 0u || job.out == 0u) {                  // nothing recorded: the sound's own layer comes back
        have[slot * 2u + layer].valid = 0; layer_off(slot * 2u + layer); quiet[slot] = 0;
        job.kind = JOB_NONE; say("");
        op1f_log(3, LOG_FILE, __LINE__, "illusions: the recording gave no sample: not kept, synth %u layer %u as it was", slot + 1u, layer + 1u);
    } else finish_import();
    rec_state = REC_IDLE;                                 // last: a new recording may start
}
static const char* ext_kind_text(u32 k) {                  // OS 1.7.3's input kind (the pack loopback): what the page shows
    return k == 0u ? "mic" : k == 1u ? "line" : k == 2u ? "radio" : k == 3u ? "usb" : k == 4u ? "resamp" : "?";
}
static void watch_rec(void) {
    if (rec_starts != rec_said_starts && rec_state != (u32)REC_IDLE && job.kind != JOB_REC) {
        rec_said_starts = rec_starts;
        if (job.kind != JOB_NONE) { have[job.slot * 2u + job.layer].valid = 0; job.kind = JOB_NONE; }   // the recording goes first
        Have to; to.kind = HAVE_OWN; to.id = 0; to.sound = to.dropped = to.done = 0; to.valid = 1; to.file = 1;
        start_import(rec_slot & 7u, rec_layer & 1u, 0, 0, 0, 1, &to);
        job.kind = JOB_REC; rec_most = 0; rec_full = 0; rec_loud = 0;
        const u32 src = rec_source;
        if (src == (u32)REC_EXT) op1f_log(3, LOG_FILE, __LINE__, "illusions: recording into synth %u layer %u from EXT (%s, kind %u), STEREO CUT %u", rec_slot + 1u, rec_layer + 1u, ext_kind_text(IL_INPUT_KIND), IL_INPUT_KIND, rec_fold);
        else op1f_log(3, LOG_FILE, __LINE__, "illusions: recording into synth %u layer %u from MASTER (after the master effect), STEREO CUT %u", rec_slot + 1u, rec_layer + 1u, rec_fold);
        say("recording");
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
    Have to; to.kind = HAVE_OWN; to.id = 0; to.sound = to.dropped = to.done = 0; to.valid = 1; to.file = 1;
    start_import(slot, layer, got.data, (u32)got.answer, got.stereo, 1, &to);
}

// One wish a frame is looked at and, when it differs from what the region holds, a job started (the shown sound first).
static void look_for_work(u32 riding) {
    if (job.kind != JOB_NONE || drop_ticket || rec_state != (u32)REC_IDLE) return;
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
            job.kind = JOB_LOAD; job.slot = slot; job.layer = layer; job.id = w.id; job.off = 0; job.file = w.file; job.tries = 0;
            job.folder = w.file ? folder_try(0) : (u32)FOLDER_OLD; il_copy(&job.to, &w, sizeof w);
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
enum { WAVE_X = 16, WAVE_W = 448, WAVE_H = 61, WAVE1_Y = 2, WAVE2_Y = 66, VALUE_Y = 160, NAME_Y = 188, VALUE_W_MOST = 72 };
enum { WAVE_TALL = 125, KEYS_Y = 130, KB_X = WAVE_X + 28, KBP = 7, KBW = 49 * KBP };   // v0.22 (Krikor): the keyboard under the panes; v0.30 (Krikor): keys a pixel narrower (KBP 7: 343 px), VEL L D M at its right
   // v0.28 (Krikor): the keyboard on every main page (dimmed without layer 2), layer 2's "2" ("drop") left of it
   // v0.21 (Krikor): panes of 61 rows (y 2-62, 66-126; layer 1 alone 2-126), the KEYS strip at y 130-140                  // v0.10: layer 1 alone (layer 2 has no sample of its own); "2 drop here" flat under it
static const int MIDDLES[4] = {38, 113, 367, 442};        // v0.16: spread to the sides (the building in the middle)
static u8 view_lo[2][WAVE_W], view_hi[2][WAVE_W];        // the shown sound's layers, a column each
static u32 view_key[2], view_done[2];                      // what the columns were made from; how many are made

// v0.14: a page that holds its picture (base 33; v0.16: skin H gone, the freespace page). Every frame the page is worked out twice: once to know what it would paint (each part's
// painting reduced to a check word and the rectangle it covers, nothing painted), once to paint only the parts that
// changed since the picture in hand was painted (the display has two pictures; each keeps its own record). Where a
// part was or is, the scene is put back first (the background, the screens, the moving people, the glow, the crystal,
// composed in a strip of memory and laid down with op1f_paint_block), then the part is painted again. The waves,
// markers, values and texts are v0.13's own drawing.
enum { IT_PANE0 = 0, IT_TEXT0, IT_PANE1, IT_TEXT1, IT_VALUE, IT_NAME = IT_VALUE + 4, IT_HELP = IT_NAME + 4, IT_STATUS, IT_KEYS, IT_TABS, IT_VEL, IT_COUNT };   // v0.30: IT_VEL, VEL L D M   // v0.23: IT_TABS, the VEL/KEYS pages' heading   // v0.21: IT_KEYS, the strip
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
static const unsigned INK = OP1F_COLOUR(0x16, 0x16, 0x16), SLAB = OP1F_COLOUR(180, 181, 183), CONCRETE = OP1F_COLOUR(181, 220, 172), MASS_INK = OP1F_COLOUR(105, 128, 100);   // v0.19 (Krikor, C3): a grey slab, the wave in the building's tones
static const unsigned OFF_FILL = OP1F_COLOUR(166, 202, 158), OFF_INK = OP1F_COLOUR(128, 156, 122), HOT_FILL = OP1F_COLOUR(0xe5, 0x28, 0x17);   // v0.16 (Krikor): past full scale in the red knob's red
static const unsigned SHADE = OP1F_COLOUR(0xd8, 0xd9, 0xdc), DIM_INK = OP1F_COLOUR(0x8c, 0x8c, 0x8c);
// v0.21 (Krikor): KEYS: zone 1's keys light lilac, zone 2's deeper; the layer numbers in their zone's colour (2 lighter to read)
// v0.22 (Krikor): layer 2's wave in the darker lilac of its keyboard zone (layer 1 as before); outside start..end paler
// 2026-12-26 (Krikor): the wave in the design's tones: each colour at its brightness in the scene's green phosphor
static const unsigned L2_FILL = OP1F_COLOUR(128, 156, 122), L2_INK = OP1F_COLOUR(70, 86, 67), L2_OFF_FILL = OP1F_COLOUR(161, 196, 153), L2_OFF_INK = OP1F_COLOUR(123, 150, 117);
static u32 pane_l2;                                       // v0.22: the pane being drawn is layer 2's
static const unsigned ZONE1_TEXT = OP1F_COLOUR(222, 214, 238), ZONE2_TEXT = OP1F_COLOUR(156, 149, 213);
static u32 keys_on_shown;                                   // v0.21: keys on for the sound shown (and a layer 2 of its own)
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
#ifdef __bfin__                                            // v0.50: by hand (illusions_filt_bfin.h): a box, a column of the wave
extern "C" void il_fill_m(unsigned short* d, u32 row, u32 w, u32 h, u32 c);
extern "C" u32 il_col_m(unsigned short* d, u32 row, int n, const unsigned short* three, u32 at);
#endif
static void pane_fill(int x, int y, int w, int h, unsigned colour) {
    unsigned m = pane_colour(colour);
    if (m >= 5u && m <= 7u) {                              // the wave's mass (T_MASS..T_HOT): its columns kept for pane_end
        const int y0 = y < pf_y ? pf_y : y, y1 = y + h > pf_y + pf_h ? pf_y + pf_h : y + h;   // v0.16: the whole column
        if (w == 1) pane_mark(x, y0, y1 - y0, m - 5u);
        else m = m == 5u ? (pane_l2 ? L2_FILL : CONCRETE) : m == 6u ? (pane_l2 ? L2_OFF_FILL : OFF_FILL) : HOT_FILL;   // (none so wide: plain)
    }
    const unsigned short c = (unsigned short)m;
    if (x < pn_x) { w -= pn_x - x; x = pn_x; }
    if (y < pn_y) { h -= pn_y - y; y = pn_y; }
    if (x + w > pn_x + pn_w) w = pn_x + pn_w - x;
    if (y + h > pn_y + pn_h) h = pn_y + pn_h - y;
#ifdef __bfin__
    if (w > 0 && h > 0) il_fill_m(pane_buf + (y - pn_y) * pn_w + (x - pn_x), 2u * (u32)pn_w, (u32)w, (u32)h, c);
#else
    for (int r = 0; r < h; ++r) { unsigned short* d = pane_buf + (y - pn_y + r) * pn_w + (x - pn_x); for (int k = 0; k < w; ++k) d[k] = c; }
#endif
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
    k = sig_mix(k, view_key[layer]); k = sig_mix(k, view_done[layer]); k = sig_mix(k, (u32)loop_view); k = sig_mix(k, drop_target);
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
// v0.30 (Krikor): a 6x9 face, only the characters used ("12DROPVELM"), each row 6 bits, the left pixel the highest
// v0.43 (Krikor): XTICNAUSB added, for the sampling source in the same face as VEL L D M; v0.44: 0, 3-9, '.', '%' for the clock's time
static const char F69_CH[] = "12DROPVELMXTICNAUSB03456789.%";
static const unsigned char F69[29][9] = {
    {12, 20, 4, 4, 4, 4, 4, 4, 31},
    {30, 33, 1, 1, 2, 4, 8, 16, 63},
    {60, 34, 33, 33, 33, 33, 33, 34, 60},
    {62, 33, 33, 33, 62, 40, 36, 34, 33},
    {63, 33, 33, 33, 33, 33, 33, 33, 63},
    {62, 33, 33, 33, 62, 32, 32, 32, 32},
    {33, 33, 33, 33, 33, 33, 18, 18, 12},
    {63, 32, 32, 32, 62, 32, 32, 32, 63},
    {32, 32, 32, 32, 32, 32, 32, 32, 63},
    {33, 51, 45, 45, 33, 33, 33, 33, 33},
    {33, 33, 18, 12, 12, 12, 18, 33, 33},                  // X
    {63, 8, 8, 8, 8, 8, 8, 8, 8},                          // T
    {28, 8, 8, 8, 8, 8, 8, 8, 28},                         // I
    {30, 33, 32, 32, 32, 32, 32, 33, 30},                  // C
    {33, 49, 41, 41, 37, 37, 35, 33, 33},                  // N
    {12, 18, 33, 33, 33, 63, 33, 33, 33},                  // A
    {33, 33, 33, 33, 33, 33, 33, 33, 30},                  // U
    {30, 33, 32, 32, 30, 1, 1, 33, 30},                    // S
    {62, 33, 33, 33, 62, 33, 33, 33, 62},                  // B
    {30, 33, 33, 33, 33, 33, 33, 33, 30},                  // 0
    {30, 33, 1, 1, 14, 1, 1, 33, 30},                      // 3
    {2, 6, 10, 18, 34, 63, 2, 2, 2},                       // 4
    {63, 32, 32, 62, 1, 1, 1, 33, 30},                     // 5
    {30, 33, 32, 32, 62, 33, 33, 33, 30},                  // 6
    {63, 1, 1, 2, 4, 8, 8, 8, 8},                          // 7
    {30, 33, 33, 33, 30, 33, 33, 33, 30},                  // 8
    {30, 33, 33, 33, 31, 1, 1, 33, 30},                    // 9
    {0, 0, 0, 0, 0, 0, 0, 12, 12},                         // .
    {48, 49, 2, 4, 8, 16, 35, 3, 0}};                      // %
static unsigned short f69_buf[9 * 80];
// flat (upright 0) or upright (1: read from bottom to top, its last row at y - 1)
static void ptext69(void* canvas, int x, int y, const char* text, unsigned colour, int upright) {
    u32 n = 0, k = 0x6939u ^ (u32)upright;
    while (text[n] && n < 11u) { k = (k ^ (u32)(unsigned char)text[n]) * 16777619u; ++n; }   // v0.43: 11 (was 9)
    if (!n) return;
    const int len = 7 * (int)n - 1, w = upright ? 9 : len, h = upright ? len : 9, y0 = upright ? y - len : y;
    pg_take(x, y0, w, h, colour ^ k, 0x6939u);
    if (!pg_on()) return;
    const unsigned short key = (unsigned short)(colour ^ 0xffffu);
    for (int i = 0; i < w * h; ++i) f69_buf[i] = key;
    for (u32 i = 0; i < n; ++i) {
        int g = 0; while (F69_CH[g] && F69_CH[g] != text[i]) ++g;
        if (!F69_CH[g]) continue;
        for (int r = 0; r < 9; ++r) for (int b = 0; b < 6; ++b)
            if (F69[g][r] & (0x20 >> b)) {
                const int X = (int)i * 7 + b;
                if (upright) f69_buf[(len - 1 - X) * 9 + r] = (unsigned short)colour; else f69_buf[r * len + X] = (unsigned short)colour;
            }
    }
    op1f_paint_block(canvas, x, y0, w, h, f69_buf, w, key);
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
        if (ch == 1u) { if (b > a) { const u32 s = codes_span(d + a, b - a); lo = (u8)s; hi = (u8)(s >> 8); } }   // v0.50
        else for (u32 i = a; i < b; ++i) { const u8 c = d[i * ch]; if (c < lo) lo = c; if (c > hi) hi = c; }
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
// v0.24: a return time in 4 characters at most (the values' 3x size): "off", "10ms".."95ms", ".10s"..".99s", "1.0s".."9.5s"
// (95107.6 / IL_RET_INC ms: 128 frames at 88.2 kHz a block)
static void ret_text(char* t, int r) {
    r = il_clamp(r, 0, 127);
    if (!r) { t[0] = 'o'; t[1] = 'f'; t[2] = 'f'; t[3] = 0; return; }
    const u32 us = il_udiv(95107600u, (u32)IL_RET_INC[r]);
    if (us < 99500u) { const u32 n = put_int(t, (int)il_udiv(us + 500u, 1000u)); t[n] = 'm'; t[n + 1u] = 's'; t[n + 2u] = 0; return; }
    if (us < 995000u) { const u32 cs = il_udiv(us + 5000u, 10000u), d = div10(cs);
        t[0] = '.'; t[1] = (char)('0' + d); t[2] = (char)('0' + (cs - 10u * d)); t[3] = 's'; t[4] = 0; return; }
    const u32 ds = il_udiv(us + 50000u, 100000u), w = div10(ds);
    t[0] = (char)('0' + w); t[1] = '.'; t[2] = (char)('0' + (ds - 10u * w)); t[3] = 's'; t[4] = 0;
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
static const unsigned FADE_FILL = OP1F_COLOUR(110, 196, 124);   // 2026-12-26 (Krikor): the fades in the design's tones (the glow's green)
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
#ifdef __bfin__
    if (w > 0 && h > 0) il_fill_m(pane_buf, 2u * (u32)w, (u32)w, (u32)h, (unsigned short)SLAB);
#else
    for (int i = 0; i < w * h; ++i) pane_buf[i] = (unsigned short)SLAB;
#endif
    const int mid = pf_y + (pf_h >> 1) - pn_y;
    if (mid >= 0 && mid < h) { unsigned short* m = pane_buf + mid * w; for (int k = 2; k < w - 2; k += 3) m[k] = (unsigned short)INK; }
}
static void pane_end(void* canvas) {                       // the mass outlined and hatched, laid down; outline, shadow, texts
    const int w = pn_w, h = pn_h;
    static const unsigned short FILL1[3] = {(unsigned short)CONCRETE, (unsigned short)OFF_FILL, (unsigned short)HOT_FILL};
    static const unsigned short FILL2[3] = {(unsigned short)L2_FILL, (unsigned short)L2_OFF_FILL, (unsigned short)HOT_FILL};   // v0.22
    const unsigned short* FILL = pane_l2 ? FILL2 : FILL1;
    const unsigned mass_ink = pane_l2 ? L2_INK : MASS_INK, off_ink = pane_l2 ? L2_OFF_INK : OFF_INK;
    for (int c = 0; c < w; ++c) {                          // each column of the mass: outline where its neighbours do not
        const int t = col_t[c], b = col_b[c];              // reach, hatching inside on (x + y) a multiple of 3
        if (t >= b) continue;
        const unsigned m = col_m[c], ink = m == 1u ? off_ink : mass_ink, fill = FILL[m];   // v0.19: the mass's own ink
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
#ifdef __bfin__
        if (yb > ya) {                                      // v0.50: the ink over et, the hatching to eb, the ink again
            const unsigned short in3[3] = {(unsigned short)ink, (unsigned short)ink, (unsigned short)ink}, ha3[3] = {(unsigned short)ink, (unsigned short)fill, (unsigned short)fill};
            const int m0 = et < ya ? ya : et > yb ? yb : et, m1 = eb < m0 ? m0 : eb > yb ? yb : eb; const u32 row = 2u * (u32)w;
            if (m0 > ya) il_col_m(d, row, m0 - ya, in3, 0u);
            if (m1 > m0) il_col_m(d + (m0 - ya) * w, row, m1 - m0, ha3, 2u * (u32)mod3[pn_x + c + m0]);
            if (yb > m1) il_col_m(d + (m1 - ya) * w, row, yb - m1, in3, 0u);
        }
        (void)k; y = yb;
#endif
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
    const int y14 = il_lvl(il_shl((int)code - 128, 7), g);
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
// v0.25: a fwdbwd turn's crossfade, a tent from a to b peaking at c at half the box's height: shaded (FADEC, down to the
// bottom) or its line (WHITE)
static void tent(void* canvas, int a, int c, int b, int y0, int h, int shade) {
    for (int x = a; x < b; ++x) {
        const int w = x < c ? c - a : b - c, d = x < c ? c - x : x - c;
        if (w <= 0) continue;
        const int k = (int)il_udiv((u32)((w - d) * (h - 2)), (u32)(2 * w));
        if (shade) pbox(canvas, x, y0 + h - 2 - k, 1, k + 2, FADEC); else pbox(canvas, x, y0 + h - 2 - k, 1, 1, WHITE);
    }
}
static void paint_wave(void* canvas, u32 slot, u32 layer, int y0, int h, const int* m, u32 zoomed, const char* info_text, u32 info_n);
// 2026-12-26 (Krikor): the ILLUSIONS title, animated, on the wave box while the instrument has no wave (just loaded, loading, no sample in
// either layer); gone as soon as there is one. A beam draws the letters (opt/page/gen_name.py, traced from his picture; no missing
// pixels: Krikor), then they flicker now and then as an old sign: a second in two, one letter, dim or off. Worked out from the
// display's clock. A step repaints only the letters it changes, straight into the picture (title_update): not the wave box.
enum { NAME_PX = 4287, NAME_LETTERS = 9, NAME_X0 = 24, NAME_X1 = 426, NAME_Y0 = 17, NAME_Y1 = 92 };   // its pixels: columns X0..X1, rows Y0..Y1 (past)
static const unsigned short NAME_END[NAME_LETTERS] = {225, 570, 915, 1465, 2080, 2305, 2947, 3672, 4287};   // past each letter's last pixel
static const unsigned short NAME_XA[NAME_LETTERS] = {21, 37, 91, 146, 201, 256, 271, 325, 380};   // each letter's columns, with the beam's
static const unsigned short NAME_XB[NAME_LETTERS] = {30, 86, 140, 195, 250, 265, 319, 374, 429};   // each letter's columns, with the beam's
static const unsigned short NAME_PATH[NAME_PX] = {        // x | y << 9, in the pane
    8728,9240,9752,8729,9241,9753,8730,9242,9754,10264,10265,10266,10776,10777,10778,11288,11289,11290,11800,11801,
    11802,12312,12313,12314,12824,12825,12826,13336,13337,13338,13848,13849,13850,14360,14361,14362,14872,14873,14874,15384,
    15385,15386,15896,15897,15898,16408,16409,16410,16920,16921,16922,17432,17433,17434,17944,17945,17946,18456,18457,18458,
    18968,18969,18970,19480,19481,19482,19992,19993,19994,20504,20505,20506,21016,21017,21018,21528,21529,21530,22040,22041,
    22042,22552,22553,22554,23064,23065,23066,23576,23577,23578,24088,24089,24090,24600,24601,24602,25112,25113,25114,25624,
    25625,25626,26136,26137,26138,26648,26649,26650,27160,27161,27162,27672,27673,27674,28184,28185,28186,28696,28697,28698,
    29208,29209,29210,29720,29721,29722,30232,30233,30234,30744,30745,30746,31256,31257,31258,31768,31769,31770,32280,32281,
    32282,32792,32793,32794,33304,33305,33306,33816,33817,33818,34328,34329,34330,34840,34841,34842,35352,35353,35354,35864,
    35865,35866,36376,36377,36378,36888,36889,36890,37400,37401,37402,37912,37913,37914,38424,38425,38426,38936,38937,38938,
    39448,39449,39450,39960,39961,39962,40472,40473,40474,40984,40985,40986,41496,41497,41498,42008,42009,42010,42520,42521,
    42522,43032,43033,43034,43544,43545,43546,44056,44057,44058,44568,44569,44570,45080,45081,45082,45592,45593,45594,46104,
    46105,46106,46616,46617,46618,8744,9256,9768,8745,9257,9769,8746,9258,9770,10280,10281,10282,10792,10793,10794,
    11304,11305,11306,11816,11817,11818,12328,12329,12330,12840,12841,12842,13352,13353,13354,13864,13865,13866,14376,14377,
    14378,14888,14889,14890,15400,15401,15402,15912,15913,15914,16424,16425,16426,16936,16937,16938,17448,17449,17450,17960,
    17961,17962,18472,18473,18474,18984,18985,18986,19496,19497,19498,20008,20009,20010,20520,20521,20522,21032,21033,21034,
    21544,21545,21546,22056,22057,22058,22568,22569,22570,23080,23081,23082,23592,23593,23594,24104,24105,24106,24616,24617,
    24618,25128,25129,25130,25640,25641,25642,26152,26153,26154,26664,26665,26666,27176,27177,27178,27688,27689,27690,28200,
    28201,28202,28712,28713,28714,29224,29225,29226,29736,29737,29738,30248,30249,30250,30760,30761,30762,31272,31273,31274,
    31784,31785,31786,32296,32297,32298,32808,32809,32810,33320,33321,33322,33832,33833,33834,34344,34345,34346,34856,34857,
    34858,35368,35369,35370,35880,35881,35882,36392,36393,36394,36904,36905,36906,37416,37417,37418,37928,37929,37930,38440,
    38441,38442,38952,38953,38954,39464,39465,39466,39976,39977,39978,40488,40489,40490,41000,41001,41002,41512,41513,41514,
    42024,42025,42026,42536,42537,42538,43048,43049,43050,43560,43561,43562,44072,44073,44074,44584,44585,44586,45096,45097,
    45098,45608,45609,45610,46120,46121,46122,46632,46633,46634,45611,46123,46635,45612,46124,46636,45613,46125,46637,45614,
    46126,46638,45615,46127,46639,45616,46128,46640,45617,46129,46641,45618,46130,46642,45619,46131,46643,45620,46132,46644,
    45621,46133,46645,45622,46134,46646,45623,46135,46647,45624,46136,46648,45625,46137,46649,45626,46138,46650,45627,46139,
    46651,45628,46140,46652,45629,46141,46653,45630,46142,46654,45631,46143,46655,45632,46144,46656,45633,46145,46657,45634,
    46146,46658,45635,46147,46659,45636,46148,46660,45637,46149,46661,45638,46150,46662,45639,46151,46663,45640,46152,46664,
    45641,46153,46665,45642,46154,46666,45643,46155,46667,45644,46156,46668,45645,46157,46669,45646,46158,46670,45647,46159,
    46671,45648,46160,46672,45649,46161,46673,45650,46162,46674,8798,9310,9822,8799,9311,9823,8800,9312,9824,10334,
    10335,10336,10846,10847,10848,11358,11359,11360,11870,11871,11872,12382,12383,12384,12894,12895,12896,13406,13407,13408,
    13918,13919,13920,14430,14431,14432,14942,14943,14944,15454,15455,15456,15966,15967,15968,16478,16479,16480,16990,16991,
    16992,17502,17503,17504,18014,18015,18016,18526,18527,18528,19038,19039,19040,19550,19551,19552,20062,20063,20064,20574,
    20575,20576,21086,21087,21088,21598,21599,21600,22110,22111,22112,22622,22623,22624,23134,23135,23136,23646,23647,23648,
    24158,24159,24160,24670,24671,24672,25182,25183,25184,25694,25695,25696,26206,26207,26208,26718,26719,26720,27230,27231,
    27232,27742,27743,27744,28254,28255,28256,28766,28767,28768,29278,29279,29280,29790,29791,29792,30302,30303,30304,30814,
    30815,30816,31326,31327,31328,31838,31839,31840,32350,32351,32352,32862,32863,32864,33374,33375,33376,33886,33887,33888,
    34398,34399,34400,34910,34911,34912,35422,35423,35424,35934,35935,35936,36446,36447,36448,36958,36959,36960,37470,37471,
    37472,37982,37983,37984,38494,38495,38496,39006,39007,39008,39518,39519,39520,40030,40031,40032,40542,40543,40544,41054,
    41055,41056,41566,41567,41568,42078,42079,42080,42590,42591,42592,43102,43103,43104,43614,43615,43616,44126,44127,44128,
    44638,44639,44640,45150,45151,45152,45662,45663,45664,46174,46175,46176,46686,46687,46688,45665,46177,46689,45666,46178,
    46690,45667,46179,46691,45668,46180,46692,45669,46181,46693,45670,46182,46694,45671,46183,46695,45672,46184,46696,45673,
    46185,46697,45674,46186,46698,45675,46187,46699,45676,46188,46700,45677,46189,46701,45678,46190,46702,45679,46191,46703,
    45680,46192,46704,45681,46193,46705,45682,46194,46706,45683,46195,46707,45684,46196,46708,45685,46197,46709,45686,46198,
    46710,45687,46199,46711,45688,46200,46712,45689,46201,46713,45690,46202,46714,45691,46203,46715,45692,46204,46716,45693,
    46205,46717,45694,46206,46718,45695,46207,46719,45696,46208,46720,45697,46209,46721,45698,46210,46722,45699,46211,46723,
    45700,46212,46724,45701,46213,46725,45702,46214,46726,45703,46215,46727,45704,46216,46728,8853,9365,9877,8854,9366,
    9878,8855,9367,9879,10389,10390,10391,10901,10902,10903,11413,11414,11415,11925,11926,11927,12437,12438,12439,12949,
    12950,12951,13461,13462,13463,13973,13974,13975,14485,14486,14487,14997,14998,14999,15509,15510,15511,16021,16022,16023,
    16533,16534,16535,17045,17046,17047,17557,17558,17559,18069,18070,18071,18581,18582,18583,19093,19094,19095,19605,19606,
    19607,20117,20118,20119,20629,20630,20631,21141,21142,21143,21653,21654,21655,22165,22166,22167,22677,22678,22679,23189,
    23190,23191,23701,23702,23703,24213,24214,24215,24725,24726,24727,25237,25238,25239,25749,25750,25751,26261,26262,26263,
    26773,26774,26775,27285,27286,27287,27797,27798,27799,28309,28310,28311,28821,28822,28823,29333,29334,29335,29845,29846,
    29847,30357,30358,30359,30869,30870,30871,31381,31382,31383,31893,31894,31895,32405,32406,32407,32917,32918,32919,33429,
    33430,33431,33941,33942,33943,34453,34454,34455,34965,34966,34967,35477,35478,35479,35989,35990,35991,36501,36502,36503,
    37013,37014,37015,37525,37526,37527,38037,38038,38039,38549,38550,38551,39061,39062,39063,39573,39574,39575,40085,40086,
    40087,40597,40598,40599,41109,41110,41111,41621,41622,41623,42134,42135,41112,41624,42136,42646,42647,42648,43158,43159,
    43160,43671,43672,42649,43161,43673,44184,44185,43162,43674,44186,44696,44697,44698,45208,45209,45210,45721,45722,44699,
    45211,45723,46234,46235,45212,45724,46236,46746,46747,46748,45725,46237,46749,45726,46238,46750,45727,46239,46751,45728,
    46240,46752,45729,46241,46753,45730,46242,46754,45731,46243,46755,45732,46244,46756,45733,46245,46757,45734,46246,46758,
    45735,46247,46759,45736,46248,46760,45737,46249,46761,45738,46250,46762,45739,46251,46763,45740,46252,46764,45741,46253,
    46765,45742,46254,46766,45743,46255,46767,45744,46256,46768,45745,46257,46769,45746,46258,46770,45747,46259,46771,45748,
    46260,46772,45749,46261,46773,45750,46262,46774,45751,46263,46775,45752,46264,46776,45753,46265,46777,45240,45241,45242,
    45754,46266,44728,44729,44730,44217,44218,44219,44731,45243,43705,43706,43707,43194,43195,43196,43708,44220,42683,42684,
    42685,43197,43709,42171,42172,42173,41660,41661,41662,42174,42686,41148,41149,41150,40637,40638,40639,41151,41663,40125,
    40126,40127,39613,39614,39615,39101,39102,39103,38589,38590,38591,38077,38078,38079,37565,37566,37567,37053,37054,37055,
    36541,36542,36543,36029,36030,36031,35517,35518,35519,35005,35006,35007,34493,34494,34495,33981,33982,33983,33469,33470,
    33471,32957,32958,32959,32445,32446,32447,31933,31934,31935,31421,31422,31423,30909,30910,30911,30397,30398,30399,29885,
    29886,29887,29373,29374,29375,28861,28862,28863,28349,28350,28351,27837,27838,27839,27325,27326,27327,26813,26814,26815,
    26301,26302,26303,25789,25790,25791,25277,25278,25279,24765,24766,24767,24253,24254,24255,23741,23742,23743,23229,23230,
    23231,22717,22718,22719,22205,22206,22207,21693,21694,21695,21181,21182,21183,20669,20670,20671,20157,20158,20159,19645,
    19646,19647,19133,19134,19135,18621,18622,18623,18109,18110,18111,17597,17598,17599,17085,17086,17087,16573,16574,16575,
    16061,16062,16063,15549,15550,15551,15037,15038,15039,14525,14526,14527,14013,14014,14015,13501,13502,13503,12989,12990,
    12991,12477,12478,12479,11965,11966,11967,11453,11454,11455,10941,10942,10943,10429,10430,10431,9917,9918,9919,9405,
    9406,9407,8893,8894,8895,14580,15092,15604,14581,15093,15605,14582,15094,15606,14067,14579,15091,14068,14069,13555,
    13556,13557,13042,13554,14066,13043,13044,12530,12531,12532,12017,12529,13041,12018,12019,11505,11506,11507,10992,11504,
    12016,10993,10994,10480,10481,10482,9967,10479,10991,9968,9969,9455,9456,9457,8942,9454,9966,8943,8944,8941,
    9453,9965,8940,9452,9964,8939,9451,9963,8938,9450,9962,8937,9449,9961,8936,9448,9960,8935,9447,9959,
    8934,9446,9958,8933,9445,9957,8932,9444,9956,8931,9443,9955,8930,9442,9954,8929,9441,9953,8928,9440,
    9952,8927,9439,9951,8926,9438,9950,8925,9437,9949,8924,9436,9948,8923,9435,9947,8922,9434,9946,8921,
    9433,9945,8920,9432,9944,8919,9431,9943,8918,9430,9942,8917,9429,9941,8916,9428,9940,8915,9427,9939,
    8914,9426,9938,9425,9937,10449,10450,10451,10961,10962,10963,10448,10960,11472,11473,11474,11984,11985,11986,11471,
    11983,12495,12496,12497,13007,13008,13009,12494,13006,13518,13519,13520,14030,14031,14032,13517,14029,14541,14542,14543,
    15053,15054,15055,14540,15052,15564,15565,15566,16076,16077,16078,16588,16589,16590,17100,17101,17102,17612,17613,17614,
    18124,18125,18126,18636,18637,18638,19148,19149,19150,19660,19661,19662,20172,20173,20174,20684,20685,20686,21196,21197,
    21198,21708,21709,21710,22220,22221,22222,22732,22733,22734,23244,23245,23246,23756,23757,23758,24269,24270,23247,23759,
    24271,24781,24782,24783,25294,25295,24272,24784,25296,25807,25808,24785,25297,25809,26319,26320,26321,26832,26833,25810,
    26322,26834,27345,27346,26323,26835,27347,27857,27858,27859,28370,28371,27348,27860,28372,27349,27861,28373,27350,27862,
    28374,27351,27863,28375,27352,27864,28376,27353,27865,28377,27354,27866,28378,27355,27867,28379,27356,27868,28380,27357,
    27869,28381,27358,27870,28382,27359,27871,28383,27360,27872,28384,27361,27873,28385,27362,27874,28386,27363,27875,28387,
    27364,27876,28388,27365,27877,28389,27366,27878,28390,27367,27879,28391,27368,27880,28392,27369,27881,28393,27370,27882,
    28394,27371,27883,28395,27372,27884,28396,27373,27885,28397,27374,27886,28398,27375,27887,28399,27376,27888,28400,28911,
    28912,27889,28401,28913,29423,29424,29425,29936,29937,28914,29426,29938,30449,30450,29427,29939,30451,30961,30962,30963,
    31474,31475,30452,30964,31476,31987,31988,30965,31477,31989,32499,32500,32501,33012,33013,31990,32502,33014,33524,33525,
    33526,34036,34037,34038,34548,34549,34550,35060,35061,35062,35572,35573,35574,36084,36085,36086,36596,36597,36598,37108,
    37109,37110,37620,37621,37622,38132,38133,38134,38644,38645,38646,39156,39157,39158,39668,39669,39670,40180,40181,40182,
    40692,40693,40694,41204,41205,41206,41716,41717,41718,41203,41715,42227,42228,42229,42739,42740,42741,42226,42738,43250,
    43251,43252,43762,43763,43764,43249,43761,44273,44274,44275,43760,44272,44784,44785,44786,45296,45297,45298,44783,45295,
    45807,45808,45809,46319,46320,46321,45806,46318,46830,46831,46832,45805,46317,46829,45804,46316,46828,45803,46315,46827,
    45802,46314,46826,45801,46313,46825,45800,46312,46824,45799,46311,46823,45798,46310,46822,45797,46309,46821,45796,46308,
    46820,45795,46307,46819,45794,46306,46818,45793,46305,46817,45792,46304,46816,45791,46303,46815,45790,46302,46814,45789,
    46301,46813,45788,46300,46812,45787,46299,46811,45786,46298,46810,45785,46297,46809,45784,46296,46808,45783,46295,46807,
    45782,46294,46806,45781,46293,46805,45780,46292,46804,45779,46291,46803,45778,46290,46802,45265,45777,46289,45266,45267,
    44753,44754,44755,44240,44752,45264,44241,44242,43728,43729,43730,43215,43727,44239,43216,43217,42703,42704,42705,42190,
    42702,43214,42191,42192,41678,41679,41680,41165,41677,42189,41166,41167,40653,40654,40655,40140,40652,41164,40141,40142,
    8963,9475,9987,8964,9476,9988,8965,9477,9989,10499,10500,10501,11011,11012,11013,11523,11524,11525,12035,12036,
    12037,12547,12548,12549,13059,13060,13061,13571,13572,13573,14083,14084,14085,14595,14596,14597,15107,15108,15109,15619,
    15620,15621,16131,16132,16133,16643,16644,16645,17155,17156,17157,17667,17668,17669,18179,18180,18181,18691,18692,18693,
    19203,19204,19205,19715,19716,19717,20227,20228,20229,20739,20740,20741,21251,21252,21253,21763,21764,21765,22275,22276,
    22277,22787,22788,22789,23299,23300,23301,23811,23812,23813,24323,24324,24325,24835,24836,24837,25347,25348,25349,25859,
    25860,25861,26371,26372,26373,26883,26884,26885,27395,27396,27397,27907,27908,27909,28419,28420,28421,28931,28932,28933,
    29443,29444,29445,29955,29956,29957,30467,30468,30469,30979,30980,30981,31491,31492,31493,32003,32004,32005,32515,32516,
    32517,33027,33028,33029,33539,33540,33541,34051,34052,34053,34563,34564,34565,35075,35076,35077,35587,35588,35589,36099,
    36100,36101,36611,36612,36613,37123,37124,37125,37635,37636,37637,38147,38148,38149,38659,38660,38661,39171,39172,39173,
    39683,39684,39685,40195,40196,40197,40707,40708,40709,41219,41220,41221,41731,41732,41733,42243,42244,42245,42755,42756,
    42757,43267,43268,43269,43779,43780,43781,44291,44292,44293,44803,44804,44805,45315,45316,45317,45827,45828,45829,46339,
    46340,46341,46851,46852,46853,14098,14610,15122,14099,14611,15123,14100,14612,15124,13587,13588,13589,14101,14613,13075,
    13076,13077,12564,12565,12566,13078,13590,12052,12053,12054,11541,11542,11543,12055,12567,11030,11031,11032,11544,12056,
    10518,10519,10520,10007,10008,10009,10521,11033,9495,9496,9497,8984,8985,8986,9498,10010,8987,9499,10011,8988,
    9500,10012,8989,9501,10013,8990,9502,10014,8991,9503,10015,8992,9504,10016,8993,9505,10017,8994,9506,10018,
    8995,9507,10019,8996,9508,10020,8997,9509,10021,8998,9510,10022,8999,9511,10023,9000,9512,10024,9001,9513,
    10025,9002,9514,10026,9003,9515,10027,9004,9516,10028,9005,9517,10029,9006,9518,10030,9007,9519,10031,9008,
    9520,10032,9009,9521,10033,9010,9522,10034,9011,9523,10035,9012,9524,10036,9013,9525,10037,10548,10549,9526,
    10038,10550,11060,11061,11062,11573,11574,10551,11063,11575,12085,12086,12087,12598,12599,11576,12088,12600,13111,13112,
    12089,12601,13113,13623,13624,13625,14136,14137,13114,13626,14138,14648,14649,14650,15161,15162,14139,14651,15163,15673,
    15674,15675,16185,16186,16187,16697,16698,16699,17209,17210,17211,17721,17722,17723,18233,18234,18235,18745,18746,18747,
    19257,19258,19259,19769,19770,19771,20281,20282,20283,20793,20794,20795,21305,21306,21307,21817,21818,21819,22329,22330,
    22331,22841,22842,22843,23353,23354,23355,23865,23866,23867,24377,24378,24379,24889,24890,24891,25401,25402,25403,25913,
    25914,25915,26425,26426,26427,26937,26938,26939,27449,27450,27451,27961,27962,27963,28473,28474,28475,28985,28986,28987,
    29497,29498,29499,30009,30010,30011,30521,30522,30523,31033,31034,31035,31545,31546,31547,32057,32058,32059,32569,32570,
    32571,33081,33082,33083,33593,33594,33595,34105,34106,34107,34617,34618,34619,35129,35130,35131,35641,35642,35643,36153,
    36154,36155,36665,36666,36667,37177,37178,37179,37689,37690,37691,38201,38202,38203,38713,38714,38715,39225,39226,39227,
    39737,39738,39739,40249,40250,40251,40761,40762,40763,41273,41274,41275,41785,41786,41787,41272,41784,42296,42297,42298,
    42808,42809,42810,42295,42807,43319,43320,43321,43831,43832,43833,43318,43830,44342,44343,44344,43829,44341,44853,44854,
    44855,45365,45366,45367,44852,45364,45876,45877,45878,46388,46389,46390,45875,46387,46899,46900,46901,45874,46386,46898,
    45873,46385,46897,45872,46384,46896,45871,46383,46895,45870,46382,46894,45869,46381,46893,45868,46380,46892,45867,46379,
    46891,45866,46378,46890,45865,46377,46889,45864,46376,46888,45863,46375,46887,45862,46374,46886,45861,46373,46885,45860,
    46372,46884,45859,46371,46883,45858,46370,46882,45857,46369,46881,45856,46368,46880,45855,46367,46879,45854,46366,46878,
    45853,46365,46877,45852,46364,46876,45851,46363,46875,45850,46362,46874,45849,46361,46873,45848,46360,46872,45335,45847,
    46359,45336,45337,44823,44824,44825,44310,44822,45334,44311,44312,43798,43799,43800,43285,43797,44309,43286,43287,42772,
    43284,43796,42773,42774,42260,42261,42262,41747,42259,42771,41748,41749,41235,41236,41237,40722,41234,41746,40723,40724,
    40210,40211,40212,39698,39699,39700,39186,39187,39188,38674,38675,38676,38162,38163,38164,37650,37651,37652,37138,37139,
    37140,36626,36627,36628,36114,36115,36116,35602,35603,35604,35090,35091,35092,34578,34579,34580,34066,34067,34068,33554,
    33555,33556,33042,33043,33044,32530,32531,32532,32018,32019,32020,31506,31507,31508,30994,30995,30996,30482,30483,30484,
    29970,29971,29972,29458,29459,29460,28946,28947,28948,28434,28435,28436,27922,27923,27924,27410,27411,27412,26898,26899,
    26900,26386,26387,26388,25874,25875,25876,25362,25363,25364,24850,24851,24852,24338,24339,24340,23826,23827,23828,23314,
    23315,23316,22802,22803,22804,22290,22291,22292,21778,21779,21780,21266,21267,21268,20754,20755,20756,20242,20243,20244,
    19730,19731,19732,19218,19219,19220,18706,18707,18708,18194,18195,18196,17682,17683,17684,17170,17171,17172,16658,16659,
    16660,16146,16147,16148,15634,15635,15636,45896,46408,46920,45897,46409,46921,45898,46410,46922,45384,45385,45386,44872,
    44873,44874,44360,44361,44362,43848,43849,43850,43336,43337,43338,42824,42825,42826,42312,42313,42314,41800,41801,41802,
    41288,41289,41290,40776,40777,40778,40264,40265,40266,39752,39753,39754,39240,39241,39242,38728,38729,38730,38216,38217,
    38218,37704,37705,37706,37192,37193,37194,36680,36681,36682,36168,36169,36170,35656,35657,35658,35144,35145,35146,34632,
    34633,34634,34120,34121,34122,33608,33609,33610,33096,33097,33098,32584,32585,32586,32072,32073,32074,31560,31561,31562,
    31048,31049,31050,30536,30537,30538,30024,30025,30026,29512,29513,29514,29000,29001,29002,28488,28489,28490,27976,27977,
    27978,27464,27465,27466,26952,26953,26954,26440,26441,26442,25928,25929,25930,25416,25417,25418,24904,24905,24906,24392,
    24393,24394,23880,23881,23882,23368,23369,23370,22856,22857,22858,22344,22345,22346,21832,21833,21834,21320,21321,21322,
    20808,20809,20810,20296,20297,20298,19784,19785,19786,19272,19273,19274,18760,18761,18762,18248,18249,18250,17736,17737,
    17738,17224,17225,17226,16712,16713,16714,16200,16201,16202,15688,15689,15690,15176,15177,15178,14664,14665,14666,14152,
    14153,14154,13640,13641,13642,13128,13129,13130,12616,12617,12618,12104,12105,12106,11592,11593,11594,11080,11081,11082,
    10568,10569,10570,10056,10057,10058,9544,9545,9546,9032,9033,9034,9547,10059,10571,11083,11595,10572,11084,11596,
    12107,12108,12619,12620,11597,12109,12621,13131,13132,13133,13644,13645,12622,13134,13646,14156,14157,14158,14669,14670,
    13647,14159,14671,15182,15183,14160,14672,15184,15694,15695,15696,16207,16208,15185,15697,16209,16719,16720,16721,17232,
    17233,16210,16722,17234,17744,17745,17746,18257,18258,17235,17747,18259,18769,18770,18771,19282,19283,18260,18772,19284,
    19795,19796,18773,19285,19797,20307,20308,20309,20820,20821,19798,20310,20822,21332,21333,21334,21845,21846,20823,21335,
    21847,22357,22358,22359,22870,22871,21848,22360,22872,23382,23383,23384,23895,23896,22873,23385,23897,24408,24409,23386,
    23898,24410,24920,24921,24922,25433,25434,24411,24923,25435,25945,25946,25947,26458,26459,25436,25948,26460,26970,26971,
    26972,27483,27484,26461,26973,27485,27995,27996,27997,28508,28509,27486,27998,28510,29021,29022,27999,28511,29023,29533,
    29534,29535,30046,30047,29024,29536,30048,30558,30559,30560,31071,31072,30049,30561,31073,31583,31584,31585,32096,32097,
    31074,31586,32098,32608,32609,32610,33121,33122,32099,32611,33123,33634,33635,32612,33124,33636,34146,34147,34148,34659,
    34660,33637,34149,34661,35171,35172,35173,35684,35685,34662,35174,35686,36196,36197,36198,36709,36710,35687,36199,36711,
    37221,37222,37223,37734,37735,36712,37224,37736,38247,38248,37225,37737,38249,38759,38760,38761,39272,39273,38250,38762,
    39274,39784,39785,39786,40297,40298,39275,39787,40299,40809,40810,40811,41322,41323,40300,40812,41324,41834,41835,41836,
    42347,42348,41325,41837,42349,42860,42861,41838,42350,42862,43372,43373,43374,43885,43886,42863,43375,43887,44397,44398,
    44399,44910,44911,43888,44400,44912,45422,45423,45424,45935,45936,44913,45425,45937,46447,46448,46449,46960,46961,45938,
    46450,46962,45426,44914,44401,44402,43889,43890,43376,43377,43378,42864,42865,42866,42352,42353,42354,41840,41841,41842,
    41328,41329,41330,40816,40817,40818,40304,40305,40306,39792,39793,39794,39280,39281,39282,38768,38769,38770,38256,38257,
    38258,37744,37745,37746,37232,37233,37234,36720,36721,36722,36208,36209,36210,35696,35697,35698,35184,35185,35186,34672,
    34673,34674,34160,34161,34162,33648,33649,33650,33136,33137,33138,32624,32625,32626,32112,32113,32114,31600,31601,31602,
    31088,31089,31090,30576,30577,30578,30064,30065,30066,29552,29553,29554,29040,29041,29042,28528,28529,28530,28016,28017,
    28018,27504,27505,27506,26992,26993,26994,26480,26481,26482,25968,25969,25970,25456,25457,25458,24944,24945,24946,24432,
    24433,24434,23920,23921,23922,23408,23409,23410,22896,22897,22898,22384,22385,22386,21872,21873,21874,21360,21361,21362,
    20848,20849,20850,20336,20337,20338,19824,19825,19826,19312,19313,19314,18800,18801,18802,18288,18289,18290,17776,17777,
    17778,17264,17265,17266,16752,16753,16754,16240,16241,16242,15728,15729,15730,15216,15217,15218,14704,14705,14706,14192,
    14193,14194,13680,13681,13682,13168,13169,13170,12656,12657,12658,12144,12145,12146,11632,11633,11634,11120,11121,11122,
    10608,10609,10610,10096,10097,10098,9584,9585,9586,9072,9073,9074,14759,15271,15783,14760,15272,15784,14761,15273,
    15785,14246,14758,15270,14247,14248,13734,13735,13736,13221,13733,14245,13222,13223,12709,12710,12711,12196,12708,13220,
    12197,12198,11684,11685,11686,11171,11683,12195,11172,11173,10659,10660,10661,10146,10658,11170,10147,10148,9634,9635,
    9636,9121,9633,10145,9122,9123,9120,9632,10144,9119,9631,10143,9118,9630,10142,9117,9629,10141,9116,9628,
    10140,9115,9627,10139,9114,9626,10138,9113,9625,10137,9112,9624,10136,9111,9623,10135,9110,9622,10134,9109,
    9621,10133,9108,9620,10132,9107,9619,10131,9106,9618,10130,9105,9617,10129,9104,9616,10128,9103,9615,10127,
    9102,9614,10126,9101,9613,10125,9100,9612,10124,9099,9611,10123,9098,9610,10122,9097,9609,10121,9096,9608,
    10120,9095,9607,10119,9094,9606,10118,9093,9605,10117,9604,10116,10628,10629,10630,11140,11141,11142,10627,11139,
    11651,11652,11653,12163,12164,12165,11650,12162,12674,12675,12676,13186,13187,13188,12673,13185,13697,13698,13699,14209,
    14210,14211,13696,14208,14720,14721,14722,15232,15233,15234,14719,15231,15743,15744,15745,16255,16256,16257,16767,16768,
    16769,17279,17280,17281,17791,17792,17793,18303,18304,18305,18815,18816,18817,19327,19328,19329,19839,19840,19841,20351,
    20352,20353,20863,20864,20865,21375,21376,21377,21887,21888,21889,22399,22400,22401,22911,22912,22913,23423,23424,23425,
    23935,23936,23937,24448,24449,23426,23938,24450,24960,24961,24962,25473,25474,24451,24963,25475,25986,25987,24964,25476,
    25988,26498,26499,26500,27011,27012,25989,26501,27013,27524,27525,26502,27014,27526,28036,28037,28038,28549,28550,27527,
    28039,28551,27528,28040,28552,27529,28041,28553,27530,28042,28554,27531,28043,28555,27532,28044,28556,27533,28045,28557,
    27534,28046,28558,27535,28047,28559,27536,28048,28560,27537,28049,28561,27538,28050,28562,27539,28051,28563,27540,28052,
    28564,27541,28053,28565,27542,28054,28566,27543,28055,28567,27544,28056,28568,27545,28057,28569,27546,28058,28570,27547,
    28059,28571,27548,28060,28572,27549,28061,28573,27550,28062,28574,27551,28063,28575,27552,28064,28576,27553,28065,28577,
    27554,28066,28578,27555,28067,28579,29090,29091,28068,28580,29092,29602,29603,29604,30115,30116,29093,29605,30117,30628,
    30629,29606,30118,30630,31140,31141,31142,31653,31654,30631,31143,31655,32166,32167,31144,31656,32168,32678,32679,32680,
    33191,33192,32169,32681,33193,33703,33704,33705,34215,34216,34217,34727,34728,34729,35239,35240,35241,35751,35752,35753,
    36263,36264,36265,36775,36776,36777,37287,37288,37289,37799,37800,37801,38311,38312,38313,38823,38824,38825,39335,39336,
    39337,39847,39848,39849,40359,40360,40361,40871,40872,40873,41383,41384,41385,41895,41896,41897,41382,41894,42406,42407,
    42408,42918,42919,42920,42405,42917,43429,43430,43431,43941,43942,43943,43428,43940,44452,44453,44454,43939,44451,44963,
    44964,44965,45475,45476,45477,44962,45474,45986,45987,45988,46498,46499,46500,45985,46497,47009,47010,47011,45984,46496,
    47008,45983,46495,47007,45982,46494,47006,45981,46493,47005,45980,46492,47004,45979,46491,47003,45978,46490,47002,45977,
    46489,47001,45976,46488,47000,45975,46487,46999,45974,46486,46998,45973,46485,46997,45972,46484,46996,45971,46483,46995,
    45970,46482,46994,45969,46481,46993,45968,46480,46992,45967,46479,46991,45966,46478,46990,45965,46477,46989,45964,46476,
    46988,45963,46475,46987,45962,46474,46986,45961,46473,46985,45960,46472,46984,45959,46471,46983,45958,46470,46982,45957,
    46469,46981,45444,45956,46468,45445,45446,44932,44933,44934,44419,44931,45443,44420,44421,43907,43908,43909,43394,43906,
    44418,43395,43396,42882,42883,42884,42369,42881,43393,42370,42371,41857,41858,41859,41344,41856,42368,41345,41346,40832,
    40833,40834,40319,40831,41343,40320,40321,
};
enum { TL_X = 22, TL_Y = 17, TL_DY = 10, TL_W = 405, TL_H = 75, TL_STEP = 5, TL_DRAW = 48 };   // its box in the pane; a step 32 ms; drawn in 48 steps
static_assert((int)TL_W * (int)TL_H <= (int)PANE_MOST, "the title's box fits the panes' buffer");
static_assert((int)NAME_X0 >= (int)TL_X && (int)NAME_X1 <= (int)TL_X + (int)TL_W && (int)NAME_Y0 >= (int)TL_Y && (int)NAME_Y1 <= (int)TL_Y + (int)TL_H, "the letters stay in the title's box");   // v0.48 had a row outside: it wrote over pg_quiet, the page froze
static const unsigned NAME_C = OP1F_COLOUR(210, 255, 200), NAME_DIM = OP1F_COLOUR(194, 214, 191);   // lit; dim: at 45 % over the slab
static u32 tl_rec_n[3], tl_rec_st[3];                     // what each picture shows of it
static u32 tl_on, tl_from, tl_at, tl_n, tl_st;             // up; since when; last seen; pixels drawn; 2 bits a letter: 0 lit, 1 dim, 2 off
static void title_step(u32 ms, u32 where) {
    if (lay_frames[where * 2u] || lay_frames[where * 2u + 1u]) { tl_on = tl_n = tl_st = 0; return; }
    if (!tl_on || ms - tl_at > 500u) { tl_on = 1; tl_from = ms; }   // comes up, or the page was away: drawn again
    tl_at = ms; tl_st = 0;
    const u32 k = (ms - tl_from) >> TL_STEP;
    if (k < (u32)TL_DRAW) { tl_n = (k * (((u32)NAME_PX << 8) / (u32)TL_DRAW)) >> 8; if (tl_n > (u32)NAME_PX) tl_n = NAME_PX; return; }
    tl_n = NAME_PX;
    const u32 q = (k - (u32)TL_DRAW) >> 1, w = q >> 4;       // 64 ms a step, 16 steps a turn
    u32 h = (w + 1u) * 2654435761u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
    const u32 l = h & 15u;
    if (l < (u32)NAME_LETTERS && ((h >> 8) >> (q & 15u) & 1u)) tl_st = (h >> 4 & 1u ? 2u : 1u) << (2u * l);
}
static void title_cols(void* canvas, int y0, int xa, int xb, u32 la, u32 lb) {   // columns xa..xb of its box, with the letters la..lb
    const int w = xb - xa;
    for (int i = 0; i < w * (int)TL_H; ++i) pane_buf[i] = (unsigned short)SLAB;
    unsigned short* const d = pane_buf - (int)TL_Y * w - xa;   // the pane's (0, 0) seen from the buffer
    for (u32 l = la; l < lb; ++l) {
        const u32 st = tl_st >> (2u * l) & 3u, e = NAME_END[l] < tl_n ? NAME_END[l] : tl_n;
        const unsigned short c = (unsigned short)(st == 1u ? NAME_DIM : NAME_C);
        if (st < 2u) for (u32 i = l ? NAME_END[l - 1u] : 0u; i < e; ++i) { const u32 v = NAME_PATH[i]; d[(int)(v >> 9) * w + (int)(v & 511u)] = c; }
    }
    if (tl_n && tl_n < (u32)NAME_PX) {                      // the beam: a white spot of 4 x 4 where it draws
        const u32 v = NAME_PATH[tl_n - 1u]; const int bx = (int)(v & 511u) - 2, by = (int)(v >> 9) - 2;
        for (int r = by; r < by + 4; ++r) for (int k = bx; k < bx + 4; ++k) if (r >= (int)TL_Y && r < (int)TL_Y + (int)TL_H && k >= xa && k < xb) d[r * w + k] = (unsigned short)WHITE;
    }
    op1f_paint_block(canvas, WAVE_X + xa, y0 + TL_Y, w, TL_H, pane_buf, w, -1);
}
static void paint_title(void* canvas, int y0, int h) {      // the slab round its box, then its box in one block (in IT_PANE0)
    const int x = WAVE_X + TL_X, y = y0 + TL_DY + TL_Y;
    pbox(canvas, WAVE_X, y0, WAVE_W, TL_DY + TL_Y, SLAB); pbox(canvas, WAVE_X, y + TL_H, WAVE_W, h - TL_DY - TL_Y - TL_H, SLAB);
    pbox(canvas, WAVE_X, y, TL_X, TL_H, SLAB); pbox(canvas, x + TL_W, y, WAVE_W - TL_X - TL_W, TL_H, SLAB);
    pg_take(x, y, TL_W, TL_H, 0, 0x7469746cu);              // (its steps are title_update's)
    if (pg_on()) title_cols(canvas, y0 + TL_DY, TL_X, TL_X + TL_W, 0, NAME_LETTERS);
}
static u32 title_update(void* canvas, u32 pic, u32 painted) {   // after the page's parts: this picture's letters that changed
    const u32 a = tl_rec_n[pic], b = tl_n, sa = tl_rec_st[pic], sb = tl_st;
    tl_rec_n[pic] = b; tl_rec_st[pic] = sb;
    if (!tl_on || painted || (a == b && sa == sb)) return 0;
    for (u32 l = 0; l < (u32)NAME_LETTERS; ++l) {
        const u32 from = l ? NAME_END[l - 1u] : 0u, to = NAME_END[l], lo = a < b ? a : b, hi = a < b ? b : a;
        if ((lo <= to && hi > from && a != b) || ((sa ^ sb) >> (2u * l) & 3u)) title_cols(canvas, WAVE1_Y + TL_DY, NAME_XA[l], NAME_XB[l], l, l + 1u);
    }
    return 1;                                             // v0.51: letters painted
}
static void paint_layer(void* canvas, u32 slot, u32 layer, int y0, int h, const int* m, u32 zoomed) {
    const u32 at = slot * 2u + layer, frames = lay_frames[at];
    pane_l2 = layer;                                     // v0.22: layer 2's wave in its own lilac
    item(IT_PANE0 + 2u * layer);                         // v0.14: the pane, its wave and markers; its texts apart
    pmark(WAVE_X, y0, WAVE_W, h);                        // the scene darkened (v0.13: a dark box)
    item(IT_TEXT0 + 2u * layer);
    char t[40];
    const int target = (drop_target & 1u) == layer;          // v0.16: the layer the next Drop fills: "1 drop here" upright, white;
    {                                                        // the other its number alone, grey
        (void)t;
        // v0.28 (Krikor): the number always flat in the margin at the pane's top; the drop layer's in a box (white, or its
        // zone's colour with keys on), dark figure; the other in grey (its zone's colour with keys on)
        const char d[2] = {(char)('1' + layer), 0};
        const unsigned zc = keys_on_shown ? (layer ? ZONE2_TEXT : ZONE1_TEXT) : 0u;
        pg_outline = 0;
        if (target) { pbox(canvas, 3, y0, 10, 11, zc ? zc : WHITE); ptext69(canvas, 5, y0 + 1, d, INK, 0); }   // v0.30 (Krikor): 10x11, 6x9 figure
        else ptext(canvas, 5, y0 + 1, d, zc ? zc : GREY, 1);
        pg_outline = 1;
        if (target) ptext69(canvas, 3, y0 + 40, "DROP", WHITE, 1);   // v0.30 (Krikor): 6x9 capitals, upright under the 10x11 box
    }
    if (!frames) {
        item(IT_PANE0 + 2u * layer);                         // v0.14: the empty slab
        const int tl = tl_on && layer == 0u && h == (int)WAVE_TALL;
        if (tl) paint_title(canvas, y0, h); else pbox(canvas, WAVE_X, y0, WAVE_W, h, SLAB);
        pbox(canvas, WAVE_X, y0, WAVE_W, 1, INK); pbox(canvas, WAVE_X, y0 + h - 1, WAVE_W, 1, INK); pbox(canvas, WAVE_X, y0, 1, h, INK); pbox(canvas, WAVE_X + WAVE_W - 1, y0, 1, h, INK);
        pbox(canvas, WAVE_X + 2, y0 + h, WAVE_W, 2, INK); pbox(canvas, WAVE_X + WAVE_W, y0 + 2, 2, h, INK);
        centred(canvas, WAVE_X + WAVE_W / 2, tl ? y0 + h - 14 : y0 + h / 2 - 3, layer ? "plays layer 1" : "empty", DIM_INK, 1);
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
    u32 xf0 = 0, xf1 = 0, pp0 = 0, pp1 = 0;                // the crossfade's zone, as render takes it (v0.25: fwdbwd's turns)
    if (loop_on) {
        L.mode = mode_of(m[vi(layer, V_MODE)]); L.fade = (u32)il_clamp(m[M_FADE + layer], 0, 100);
        const u32 xn = il_xf_len(&L);
        if (xn) { xf0 = L.mode == (u32)IL_BWD ? ls : le - xn; xf1 = xf0 + xn; }
        pp0 = il_pp_len(&L, 0); pp1 = il_pp_len(&L, 1);   // v0.25: fwdbwd's turns (0 in FWD / BWD)
    }
    // v0.25: a fwdbwd turn's crossfade: the mirror's share, half at the turn (the loop's first frame ls, its last le - 1),
    // none pp frames away on either side: drawn as a tent of half the pane's height. Its height (0: none) at frame f:
    auto pp_k = [&](u32 f) -> int {
        int k = 0;
        for (u32 e = 0; e < 2u; ++e) {
            const u32 n = e ? pp1 : pp0, c = e ? le - 1u : ls; if (!n) continue;
            const u32 d = f > c ? f - c : c - f;
            if (d < n) { const int kk = (int)il_udiv((n - d) * (u32)(h - 2), 2u * n); if (kk > k) k = kk; }
        }
        return k;
    };
    const u32 marks[4] = {L.play_start, L.play_end - 1u, ls, le - 1u};
    // v0.33b (Krikor): the markers in EDIT's knob colours, the same for both layers: start blue, end ochre, loop start / end in the
    // lighter grey / red (v0.10-v0.32: layer 1 blue / ochre, layer 2 grey / red, after v0.32's knobs)
    const unsigned c_mark[4] = {KNOB_COLOUR[0], KNOB_COLOUR[1], LIGHT[2], LIGHT[3]};
    const int half = h / 2 - 1, mid = y0 + h / 2;
    if (zoomed < 4u) {                                     // zoom: 448 frames, one a column, around the point turned with shift
        const u32 field = field_of(zoomed);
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
            const int pk = pp0 | pp1 ? pp_k(f) : 0;         // v0.25: a fwdbwd turn's crossfade shaded
            if (pk) pbox(canvas, WAVE_X + (int)x, y0 + h - 2 - pk, 1, pk + 2, FADEC);
            u32 hot = 0; const int y = wave_y(mid, half, d[f * ch], g, &hot);
            pbox(canvas, WAVE_X + (int)x, y < mid ? y : mid, 1, (y < mid ? mid - y : y - mid) + 1, !in ? WAVE_OFF : hot ? HOT : WAVE);
            if (pk) pbox(canvas, WAVE_X + (int)x, y0 + h - 2 - pk, 1, 1, WHITE);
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
            pos_text(t, ls); ptext(canvas, WAVE_X + (int)hw + 6, y0 + 2, t, KNOB_COLOUR[2], 1);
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
        for (u32 e = 0; e < 2u; ++e) {                     // v0.25: fwdbwd's turns, each a tent of half the height
            const u32 n = e ? pp1 : pp0, c = e ? le - 1u : ls; if (!n) continue;
            tent(canvas, x_of(c + 1u - n, frames), x_of(c, frames), x_of(c + n, frames), y0, h, 1);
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
    if (loop_on)
        for (u32 e = 0; e < 2u; ++e) {                     // v0.25: the tents' lines over the wave
            const u32 n = e ? pp1 : pp0, c = e ? le - 1u : ls; if (!n) continue;
            tent(canvas, x_of(c + 1u - n, frames), x_of(c, frames), x_of(c + n, frames), y0, h, 0);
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
    if (loop_view == VIEW_EDIT && layer == (drop_target & 1u) && !loop_on) ptext(canvas, WAVE_X + 14, y0 + 2, "loop off", GREY, 1);   // v0.33: the drop layer in EDIT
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
// v0.21 (Krikor): the KEYS strip under layer 2: 7 octaves C1..B7 (notes 24..107), 8 px a white key, drawn in one buffer and
// laid down in one block. Keys on: zone 1 light lilac, zone 2 deeper, the keys of the fade from one to the other; over the
// fade a ramp rising from its start to its end, the keys under it in negative tinted olive (Krikor's choice C) under a light
// ochre edge; the split (the fade's centre without its offset) in the blue knob's colour; "1 | 2" at the right in the zones'
// colours. Keys off: the keys dimmed and the way in written over them. No division (il_udiv).
static unsigned short kb_buf[392 * 11];
static int note_x(int n) {                                  // a note's left edge in the strip (0..392)
    if (n < 24) return 0;
    if (n >= 108) return KBW;
    static const int SX[12] = {0, KBP - 3, KBP, 2 * KBP - 3, 2 * KBP, 3 * KBP, 4 * KBP - 3, 4 * KBP, 5 * KBP - 3, 5 * KBP, 6 * KBP - 3, 6 * KBP};
    int o = 0; n -= 24; while (n >= 12) { n -= 12; ++o; }
    return o * 7 * KBP + SX[n];
}
static unsigned kmix(unsigned a, unsigned b, int w) {       // 0x rrggbb colours, w 0..256 toward b
    const int r = ((int)((a >> 16) & 255u) * (256 - w) + (int)((b >> 16) & 255u) * w) >> 8;
    const int g = ((int)((a >> 8) & 255u) * (256 - w) + (int)((b >> 8) & 255u) * w) >> 8;
    const int bl = ((int)(a & 255u) * (256 - w) + (int)(b & 255u) * w) >> 8;
    return OP1F_COLOUR(r, g, bl);
}
static void paint_vlabel(void* canvas, int y, const int* m, u32 where);
static void paint_keys(void* canvas, int y, const int* m, u32 where, int can = 1) {
    item(IT_KEYS);
    u32 lit[4] = {0, 0, 0, 0};                              // v0.22 (Krikor): the notes being played, with keys on only: light
    if (can && m[M_KEYS])                                  // grey on the darker zone, dark grey on the lighter, light grey black keys
        for (u32 k = 0; k < 8u; ++k) { const u32 n = lit_note[where & 7u][k]; if (n) lit[((n - 1u) >> 5) & 3u] |= 1u << ((n - 1u) & 31u); }
    const u32 lsig = lit[0] * 0x9e3779b1u ^ lit[1] * 0x85ebca6bu ^ lit[2] * 0xc2b2ae35u ^ lit[3] * 0x27d4eb2fu;
    const int on = can && m[M_KEYS] != 0, split = il_clamp(m[M_SPLIT], 0, 127), xf = il_clamp(m[M_XFADE], 0, XFADE_MOST), off = il_clamp(m[M_XOFF], -XOFF_MOST, XOFF_MOST);
    const int lo = split + off - (xf >> 1), hi = lo + xf;
    const u32 sig = 0x6b657973u ^ ((u32)on << 30) ^ ((u32)split << 20) ^ ((u32)xf << 12) ^ ((u32)(off + 32) << 4);
    pg_take(KB_X, y, KBW, 11, sig ^ lsig, 0x6b627566u ^ (lit[0] | lit[1] | lit[2] | lit[3] ? 0x100000u : 0u));
    if (pg_on()) {
        static const int WHITE_OF[7] = {0, 2, 4, 5, 7, 9, 11};
        const unsigned Z1 = 0xded6eeu, Z2 = 0x6a659cu;
        for (int i = 0; i < 392 * 11; ++i) kb_buf[i] = 0;
        for (int o = 0, i = 0; o < 7; ++o)
            for (int k = 0; k < 7; ++k, ++i) {
                const int n = 24 + 12 * o + WHITE_OF[k];
                unsigned c = OP1F_COLOUR(0x55, 0x55, 0x5c);
                if (on) {                                   // zone 1, zone 2, or the fade's place (straight, for the eye)
                    int w = 0;
                    if (xf == 0) w = n >= split + off ? 256 : 0;
                    else if (n >= hi) w = 256;
                    else if (n > lo) w = (int)il_udiv((u32)(n - lo) << 8, (u32)xf);
                    c = kmix(Z1, Z2, w);
                }
                if ((lit[n >> 5] >> (n & 31)) & 1u) {          // v0.22: played: the zone's colour light or dark (its green, x 2)
                    c = ((c >> 5) & 63u) >= 40u ? OP1F_COLOUR(0x3c, 0x3c, 0x42) : OP1F_COLOUR(0xd4, 0xd4, 0xd8);
                }
                for (int r = 0; r < 11; ++r) for (int x = 0; x < KBP - 1; ++x) kb_buf[r * 392 + KBP * i + x] = (unsigned short)c;
                if (n == 60) kb_buf[9 * 392 + KBP * i + (KBP - 1) / 2] = (unsigned short)(on ? INK : DARK);   // middle C
            }
        for (int i = 0; i < 48; ++i) {                      // the black keys, over the white ones (none after e and b)
            int k = i, ko = 0; while (k >= 7) { k -= 7; ++ko; }
            if (k == 2 || k == 6) continue;
            static const int BLACK_OF[7] = {1, 3, 0, 6, 8, 10, 0};   // the black key after white key k (none after e and b)
            const int n = 24 + 12 * ko + BLACK_OF[k];
            const int lt = (lit[n >> 5] >> (n & 31)) & 1;     // v0.22: played
            for (int r = 0; r < 6; ++r) for (int x = 0; x < KBP - 3; ++x) kb_buf[r * 392 + KBP * i + KBP - 3 + x] = (unsigned short)(lt ? OP1F_COLOUR(0xd4, 0xd4, 0xd8) : on ? INK : OP1F_COLOUR(0x2a, 0x2a, 0x2e));
        }
        if (on && xf) {                                     // the ramp
            const int xa = note_x(lo), xb = note_x(hi);
            for (int x = xa; x < xb; ++x) {
                const int h = 1 + (int)il_udiv((u32)(10 * (x - xa) + ((xb - xa) >> 1)), (u32)(xb - xa));
                for (int r = 11 - h; r < 11; ++r) {
                    unsigned short* d = &kb_buf[r * 392 + x];
                    if (r == 11 - h) { *d = (unsigned short)OP1F_COLOUR(0xd8, 0xb8, 0x68); continue; }   // its edge, light ochre
                    const int R = 255 - ((*d >> 11) << 3), G = 255 - (((*d >> 5) & 63) << 2), B = 255 - ((*d & 31) << 3);
                    *d = (unsigned short)OP1F_COLOUR((R * 3 + 74) >> 2, (G * 3 + 81) >> 2, (B * 3 + 24) >> 2);   // negative, tinted olive
                }
            }
        }
        op1f_paint_block(canvas, KB_X, y, KBW, 11, kb_buf, 392, 1);
    }
    if (on) {
        pbox(canvas, KB_X + note_x(split) - 1, y - 1, 2, 13, KNOB_COLOUR[0]);   // the split
    } else {
        static const char HINT[] = "key/vel map: shift+grey click";   // v0.33
        const int w = 6 * (int)(sizeof HINT - 1) - 1, x = KB_X + KBW / 2 - (w >> 1);
        pbox(canvas, x - 4, y, w + 8, 11, EDGE);
        pg_outline = 0; ptext(canvas, x, y + 2, HINT, WHITE, 1); pg_outline = 1;   // v0.30: no "off" (VEL L D M there)
    }
    paint_vlabel(canvas, y, m, where);
}
// v0.42 (Krikor, PLAN_v042 rounds 2-4): on SAMPLING with EXT or MASTER, and while a Drop or a recording is imported there,
// the strip under the waves shows (Claude's layout, not Krikor's) the source ("drop", "ext" and the input's kind, "master";
// on red while recording), the meter M1 (with EXT / MASTER: -36..+9 dB, 4 px a dB, the stage's peak + DRIVE, red past
// 0, the analog stages' clip point, a white tick there) and a little clock: while recording its hand turns once a second
// with the seconds held beside it; during a Drop's import the hand shows the part done, with the percent.
static const unsigned METER_ON = OP1F_COLOUR(0xed, 0xea, 0x5e), METER_BACK = OP1F_COLOUR(0x28, 0x50, 0x3a);   // 2026-12-26 (Krikor): the Mirage display's colours (his video): LED yellow on its green window
enum { MT_W = 180, MT_X = 240 - MT_W / 2,                // v0.43 (Krikor): the meter centred on the screen
       MT_LOW = -36, MT_HIGH = 9, MT_PX = 4, MT_ZERO = -MT_LOW * MT_PX, CK_X = KB_X + KBW + 8 };   // v0.44 (Krikor): the clock where VEL L D M is
static const signed char DIAL[40][2] = {{0,3},{0,4},{0,5},{0,6},{0,7},{1,1},{1,2},{1,3},{1,7},{1,8},{1,9},{2,1},{2,9},{3,0},{3,1},{3,9},{3,10},{4,0},{4,10},{5,0},
    {5,10},{6,0},{6,10},{7,0},{7,1},{7,9},{7,10},{8,1},{8,9},{9,1},{9,2},{9,3},{9,7},{9,8},{9,9},{10,3},{10,4},{10,5},{10,6},{10,7}};
static const signed char HAND[12][4][2] = {{{5,4},{5,3},{5,2},{5,1}}, {{6,4},{6,3},{6,2},{7,2}}, {{6,4},{7,4},{8,3},{8,3}}, {{6,5},{7,5},{8,5},{9,5}},
    {{6,6},{7,6},{8,6},{8,7}}, {{6,6},{6,7},{6,8},{7,8}}, {{5,6},{5,7},{5,8},{5,9}}, {{4,6},{4,7},{3,8},{3,8}}, {{4,6},{3,6},{2,7},{2,7}},
    {{4,5},{3,5},{2,5},{1,5}}, {{4,4},{3,4},{2,3},{2,3}}, {{4,4},{4,3},{3,2},{3,2}}};
static int rec_row_on(u32 where) {                         // the strip shows the sampling row (SAMPLING only)
    if (loop_view != VIEW_SAMPLING) return 0;
    if (rec_source != (u32)REC_DROP || (rec_state != (u32)REC_IDLE && (rec_slot & 7u) == where)) return 1;
    return (job.kind == JOB_FEED || job.kind == JOB_REC) && job.own && job.slot == where;
}
static void paint_vlabel(void* canvas, int y, const int* m, u32 where);
static void paint_rec(void* canvas, int y, const int* m, u32 where) {
    item(IT_KEYS);
    const u32 src = rec_source;
    const int recording = rec_state != (u32)REC_IDLE && (rec_slot & 7u) == where;
    const int dropping = !recording && job.kind == JOB_FEED && job.own && job.slot == where && job.frames;
    char t[24]; u32 n = 0;
    for (const char* c = src == (u32)REC_EXT ? "EXT " : src == (u32)REC_MASTER ? "MASTER" : "DROP"; *c; ++c) t[n++] = *c;
    if (src == (u32)REC_EXT) for (const char* c = ext_kind_text(IL_INPUT_KIND); *c && n < 10u; ++c) t[n++] = (char)(*c >= 'a' && *c <= 'z' ? *c - 32 : *c);
    t[n] = 0;                                                // v0.43 (Krikor): VEL L D M's face, at the left as VEL L D M at the right
    pg_outline = 0; ptext69(canvas, KB_X, y + 1, t, recording ? KNOB_COLOUR[3] : WHITE, 0); pg_outline = 1;
    if (src != (u32)REC_DROP) {
        const int drive = il_clamp(m[M_DRIVE], -IL_KNOB_LEAST, IL_KNOB_MOST);
        const int lv = meter_db <= -60 ? MT_LOW : il_clamp(meter_db + drive, MT_LOW, MT_HIGH), px = (lv - MT_LOW) * MT_PX;
        pbox(canvas, MT_X, y + 2, MT_W, 7, METER_BACK);
        pbox(canvas, MT_X, y + 2, px < MT_ZERO ? px : MT_ZERO, 7, METER_ON);
        if (px > MT_ZERO) pbox(canvas, MT_X + MT_ZERO, y + 2, px - MT_ZERO, 7, KNOB_COLOUR[3]);
        pbox(canvas, MT_X + MT_ZERO, y, 1, 11, WHITE);       // the clip point
    }
    const unsigned dc = recording ? KNOB_COLOUR[3] : dropping ? WHITE : GREY;
    item(IT_VEL);                                            // v0.44 (Krikor): the clock and its time in VEL L D M's place and face
    for (int i = 0; i < 40; ++i) pbox(canvas, CK_X + DIAL[i][0], y + DIAL[i][1], 1, 1, dc);
    u32 hand = 0; t[0] = 0;
    if (recording) {
        const u32 wr = rec_wr; hand = il_udiv(wr, 3675u); hand -= 12u * il_udiv(hand, 12u);   // 12 steps a second
        const u32 t10 = il_udiv(wr, 4410u), s = il_udiv(t10, 10u);
        n = put_int(t, (int)s); t[n++] = '.'; t[n++] = (char)('0' + (t10 - 10u * s)); t[n++] = 'S'; t[n] = 0;
    } else if (dropping) {
        const u32 pc = il_udiv(job.pos * 100u, job.frames); hand = il_udiv(pc * 12u, 100u); if (hand > 11u) hand = 11u;
        n = put_int(t, (int)pc); t[n++] = '%'; t[n] = 0;
    }
    pbox(canvas, CK_X + 5, y + 5, 1, 1, dc);
    for (int i = 0; i < 4; ++i) pbox(canvas, CK_X + HAND[hand][i][0], y + HAND[hand][i][1], 1, 1, dc);
    if (t[0]) { pg_outline = 0; ptext69(canvas, CK_X + 15, y + 1, t, WHITE, 0); pg_outline = 1; }
    (void)m;
}
// v0.23 (Krikor) VEL: on a vel page the strip is the velocity axis, 0..127 left to right, 3 px a velocity (x 4..387 of the
// 392). vel mix: each velocity in the colour of the layer it plays (zone 1 light lilac, zone 2 deeper, between them the
// blend); vel det / vel mod: light where the amount is 0, deeper where it is whole. Over the fade the ramp as keymap's (its height: layer 2's share; the curve for det / mod). The split in the blue knob's
// colour; ticks every 16; with the page on, each held note's velocity lit as keymap's keys. Page off: dimmed, "off".
static int vx(int vel) { return 4 + (vel * (KBW - 8) >> 7); }   // v0.30 (Krikor): a velocity's left edge in the strip
// v0.33: one VEL page, one curve (vel mix's values): on while any of vel mix / det / mod is; vel mix's way when it is on
static void paint_vel(void* canvas, int y, const int* m, u32 where) {
    item(IT_KEYS);
    const u32 pg = (u32)KP_MIX;
    const int mix = m[vm(KP_MIX, VF_ON)] != 0, on = mix || m[vm(KP_DET, VF_ON)] != 0 || m[vm(KP_MOD, VF_ON)] != 0;
    const int split = il_clamp(m[vm(pg, VF_SPLIT)], 0, 127), xf = il_clamp(m[vm(pg, VF_XFADE)], 0, VXF_MOST);
    const int rev = mix && m[vm(pg, VF_GREY)] != 0, voff = il_clamp(m[M_VOFF], -VOFF_MOST, VOFF_MOST);   // v0.34: the offset
    u32 lit[4] = {0, 0, 0, 0};
    if (on) for (u32 k = 0; k < 8u; ++k) { const u32 n = lit_vel[where & 7u][k]; if (n) lit[((n - 1u) >> 5) & 3u] |= 1u << ((n - 1u) & 31u); }
    const u32 lsig = lit[0] * 0x9e3779b1u ^ lit[1] * 0x85ebca6bu ^ lit[2] * 0xc2b2ae35u ^ lit[3] * 0x27d4eb2fu;
    const u32 sig = 0x76656c00u ^ (pg << 28) ^ ((u32)on << 27) ^ ((u32)split << 19) ^ ((u32)xf << 11) ^ ((u32)(rev ? 1 : 0) << 10) ^ ((u32)(voff + 64) << 2);
    pg_take(KB_X, y, KBW, 11, sig ^ lsig, 0x76627566u ^ (lit[0] | lit[1] | lit[2] | lit[3] ? 0x100000u : 0u));
    if (pg_on()) {
        const unsigned Z1 = 0xded6eeu, Z2 = 0x6a659cu;
        for (int i = 0; i < 392 * 11; ++i) kb_buf[i] = 0;
        for (int vel = 0; vel < 128; ++vel) {
            const il_u32 t = il_vel_t(vel, split, xf, voff);
            const int share = (int)(rev ? 65536u - t : t);    // layer 2's share (vel mix), the curve (det / mod)
            unsigned c = on ? kmix(Z1, Z2, share >> 8) : OP1F_COLOUR(0x55, 0x55, 0x5c);
            if ((lit[vel >> 5] >> (vel & 31)) & 1u) c = ((c >> 5) & 63u) >= 40u ? OP1F_COLOUR(0x3c, 0x3c, 0x42) : OP1F_COLOUR(0xd4, 0xd4, 0xd8);
            const int x0 = vx(vel), vw = vx(vel + 1) - x0;
            for (int r = 0; r < 11; ++r) for (int x = 0; x < vw; ++x) kb_buf[r * 392 + x0 + x] = (unsigned short)c;
            if ((vel & 15) == 0 || vel == 127) { kb_buf[9 * 392 + x0 + 1] = kb_buf[10 * 392 + x0 + 1] = (unsigned short)(on ? INK : DARK); }   // the ticks
            if (on && t > 0u && t < 65536u) {                // the ramp, over the fade(s)
                const int h = 1 + ((10 * share + 32768) >> 16);
                for (int x = 0; x < vw; ++x)
                    for (int r = 11 - h; r < 11; ++r) {
                        unsigned short* d = &kb_buf[r * 392 + x0 + x];
                        if (r == 11 - h) { *d = (unsigned short)OP1F_COLOUR(0xd8, 0xb8, 0x68); continue; }
                        const int R = 255 - ((*d >> 11) << 3), G = 255 - (((*d >> 5) & 63) << 2), B = 255 - ((*d & 31) << 3);
                        *d = (unsigned short)OP1F_COLOUR((R * 3 + 74) >> 2, (G * 3 + 81) >> 2, (B * 3 + 24) >> 2);
                    }
            }
        }
        op1f_paint_block(canvas, KB_X, y, KBW, 11, kb_buf, 392, 1);
    }
    if (on) pbox(canvas, KB_X + vx(split), y - 1, 2, 13, KNOB_COLOUR[0]);   // the split
    paint_vlabel(canvas, y, m, where);
}
static const unsigned VL_OFF = OP1F_COLOUR(0x6a, 0x6a, 0x72);
static const unsigned VL_C[3] = {OP1F_COLOUR(222, 214, 238), OP1F_COLOUR(170, 162, 228), OP1F_COLOUR(229, 40, 23)};   // A: layer lilac, osc 2 lilac, mod red
// v0.30 (Krikor): right of the keyboard, "VEL L D M" in the 6x9 face: VEL white when a vel page is on, each letter its colour when its page is on
static void paint_vlabel(void* canvas, int y, const int* m, u32 where) {
    item(IT_VEL);                                            // its own item: a change repaints only its corner
    int x = KB_X + KBW + 8;
    const int on[3] = {m[vm(KP_MIX, VF_ON)] != 0, m[vm(KP_DET, VF_ON)] != 0, m[vm(KP_MOD, VF_ON)] != 0}, any = on[0] | on[1] | on[2];
    pg_outline = 0;
    ptext69(canvas, x, y + 1, "VEL", any ? WHITE : VL_OFF, 0);
    {   int v = 0; if (any) for (u32 k = 0; k < 8u; ++k) if (lit_vel[where & 7u][k] > v) v = lit_vel[where & 7u][k];
        pbox(canvas, x, y + 10, 20, 1, 0u);   // (its row cleared)
        if (v) pbox(canvas, x, y + 10, 1 + (int)il_udiv((u32)(19 * (v - 1)), 126u), 1, WHITE); }
    x += 27;
    static const char L[3][2] = {"L", "D", "M"};
    for (u32 p = 0; p < 3u; ++p) {
        ptext69(canvas, x, y + 1, L[p], on[p] ? VL_C[p] : VL_OFF, 0);
        if (on[p] && m[vm(p + 1u, VF_RET)]) pbox(canvas, x + 7, y + 1, 2, 2, VL_C[p]);
        x += 11;
    }
    pg_outline = 1;
}
// v0.23: the pages' heading in the free rows under the strip, at the left (KEYS view only): the page shown underlined in
// white, each page's name light lilac when on, dim grey when off
static void paint_tabs(void* canvas, const int* m) {
    item(IT_TABS);
    if (loop_view != VIEW_KEYMAP && loop_view != VIEW_VEL) return;   // v0.33: EDIT MAP's two pages
    static const char TAB[2][7] = {"keymap", "vel"};
    const u32 pg = loop_view == VIEW_VEL ? 1u : 0u;
    int x = WAVE_X;
    for (u32 p = 0; p < 2u; ++p) {
        const int on = p == 0u ? m[M_KEYS] != 0 : (m[vm(KP_MIX, VF_ON)] | m[vm(KP_DET, VF_ON)] | m[vm(KP_MOD, VF_ON)]) != 0;
        int n = 0; while (TAB[p][n]) ++n;
        const int w = 6 * n - 1;
        ptext(canvas, x, KEYS_Y + 14, TAB[p], on ? ZONE1_TEXT : OP1F_COLOUR(0x6a, 0x6a, 0x72), 1);
        if (p == pg) pbox(canvas, x, KEYS_Y + 22, w, 1, WHITE);
        x += w + 9;
    }
}
static void paint(void* canvas, u32 where, u32 how, u32 shift) {
    int v[PARAMS], m[MORES];
    for (u32 i = 0; i < (u32)PARAMS; ++i) if (op1f_param_heard(&op1f_card_illusions, ASK_ENGINE, where, i, &v[i]) != 0) v[i] = 0;
    for (u32 i = 0; i < (u32)MORES; ++i) if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, i, &m[i]) != 0) m[i] = 0;
    const u32 view = (u32)loop_view, dl = drop_target & 1u;   // v0.33: EDIT WS shows the drop layer's values
    const u32 z = view == (u32)VIEW_EDIT && shift ? zoom_knob : 4u;   // shift held in EDIT: the drop layer's point last turned, zoomed
    keys_on_shown = lay_frames[where * 2u + 1u] != 0u && m[M_KEYS] != 0;   // v0.21
    if (lay_frames[where * 2u + 1u] == 0u) {                 // v0.10: layer 2 plays layer 1's sample: layer 1 taller, layer 2 a line
        paint_layer(canvas, where, 0, WAVE1_Y, WAVE_TALL, m, dl == 0u ? z : 4u);
        if (view == (u32)VIEW_VEL) paint_vel(canvas, KEYS_Y, m, where);   // v0.23: det / mod work without layer 2
        else if (rec_row_on(where)) paint_rec(canvas, KEYS_Y, m, where);   // v0.42
        else paint_keys(canvas, KEYS_Y, m, where, 0);        // v0.28 (Krikor): the keyboard always there, dimmed without layer 2
        { item(IT_TEXT1); const int tg = dl == 1u; pg_outline = 0;   // layer 2's number left of the keyboard
          if (tg) { pbox(canvas, 3, KEYS_Y, 10, 11, WHITE); ptext69(canvas, 5, KEYS_Y + 1, "2", INK, 0); ptext69(canvas, 15, KEYS_Y + 1, "DROP", WHITE, 0); }   // v0.30 (Krikor): 6x9
          else ptext(canvas, 5, KEYS_Y + 2, "2", GREY, 1);
          pg_outline = 1; }
    } else {
        paint_layer(canvas, where, 0, WAVE1_Y, WAVE_H, m, dl == 0u ? z : 4u);
        paint_layer(canvas, where, 1, WAVE2_Y, WAVE_H, m, dl == 1u ? z : 4u);
        if (view == (u32)VIEW_VEL) paint_vel(canvas, KEYS_Y, m, where);   // v0.23
        else if (rec_row_on(where)) paint_rec(canvas, KEYS_Y, m, where);   // v0.42
        else paint_keys(canvas, KEYS_Y, m, where);           // v0.21 (v0.22: where, for the lit keys)
    }
    paint_tabs(canvas, m);                                   // v0.23
    static const char N_MAIN[4][12] = {"freq", "reso", "osc2 detune", "layer mix"};
    static const char MOD_NAME[IL_MODS][8] = {"ring", "fm", "am", "sync"};   // v0.18
    char t[16];
    for (u32 k = 0; k < 4u; ++k) {
        item(IT_VALUE + k);
        const char* name = "";
        t[0] = 0;
        if (view == (u32)VIEW_VEL) {                        // v0.33: one VEL page, one curve (vel mix's values shown)
            const int mix = m[vm(KP_MIX, VF_ON)] != 0, way = m[vm(KP_MIX, VF_GREY)] != 0;
            const int any = mix || m[vm(KP_DET, VF_ON)] != 0 || m[vm(KP_MOD, VF_ON)] != 0;
            // v0.34 (Krikor): blue SPLIT (shift: vel mix's RETURN), ochre XFADE (shift: its OFFSET), grey DETUNE (shift: its
            // RETURN), red MOD AMT (shift: its RETURN); amounts 0 = off; each return its own (v0.33: one shared, on red)
            static const u32 RET_OF[4] = {KP_MIX, 0, KP_DET, KP_MOD};
            const int voff = il_clamp(m[M_VOFF], -VOFF_MOST, VOFF_MOST);
            if (shift && k != 1u) {
                name = k == 0u ? "mix return" : k == 2u ? "det return" : "mod return";
                const int r = m[vm(RET_OF[k], VF_RET)]; ret_text(t, r);
                const int lit = k == 0u ? mix : m[vm(RET_OF[k], VF_ON)] != 0;
                val_put(k, t, r && lit ? KNOB_COLOUR[k] : GREY, 3);
            } else if (k == 0u) { name = !mix ? "vel mix off" : way ? "vel mix 2>1" : "vel mix 1>2"; put_int(t, il_clamp(m[vm(KP_MIX, VF_SPLIT)], 0, 127)); val_put(k, t, mix ? KNOB_COLOUR[k] : GREY, 3); }   // v0.35 (Krikor): grey while vel mix is off, even with det / mod on
            else if (k == 1u && shift) { name = "offset vel"; u32 n = 0; if (voff > 0) t[n++] = '+'; put_int(t + n, voff); val_put(k, t, any ? KNOB_COLOUR[k] : GREY, 3); }
            else if (k == 1u) {
                static char xn[16]; u32 j = 0; for (const char* c = "xfade vel"; *c; ++c) xn[j++] = *c;
                if (voff) { xn[j++] = ' '; if (voff > 0) xn[j++] = '+'; j += put_int(xn + j, voff); }
                xn[j] = 0; name = xn;
                put_int(t, il_clamp(m[vm(KP_MIX, VF_XFADE)], 0, VXF_MOST)); val_put(k, t, any ? KNOB_COLOUR[k] : GREY, 3);
            } else {                                         // grey DETUNE, red MOD AMT; 0 = off
                const u32 p = k == 3u ? (u32)KP_MOD : (u32)KP_DET; name = k == 3u ? "osc1 mod" : "osc2 det";   // v0.35 (Krikor): were "mod amt" / "detune"
                const int a = il_clamp(m[vm(p, VF_GREY)], -VMOD_MOST, VMOD_MOST);
                if (a) { u32 n = 0; if (a > 0) t[n++] = '+'; put_int(t + n, a); } else { t[0] = 'o'; t[1] = 'f'; t[2] = 'f'; t[3] = 0; }
                val_put(k, t, a ? KNOB_COLOUR[k] : GREY, 3);
            }
        } else if (view == (u32)VIEW_KEYMAP) {               // v0.21: SPLIT, XFADE (shift: OFFSET), OCT 1, OCT 2
            static const char NOTE[12][3] = {"c", "c#", "d", "d#", "e", "f", "f#", "g", "g#", "a", "a#", "b"};
            static char kn[1][16];
            const int on = m[M_KEYS] != 0, off = il_clamp(m[M_XOFF], -XOFF_MOST, XOFF_MOST);
            if (k == 0u) {
                name = "keymap";                             // the page's name (its value: the split)
                int n = il_clamp(m[M_SPLIT], 0, 127), o = 0; while (n >= 12) { n -= 12; ++o; }
                u32 j = 0; for (const char* c = NOTE[n]; *c; ++c) t[j++] = *c;
                put_int(t + j, o - 1);                       // c4 = note 60
            } else if (k == 1u) {
                u32 j = 0;
                if (shift) {                                 // OFFSET on shift + ochre
                    for (const char* c = "offset st"; *c; ++c) kn[0][j++] = *c;
                    u32 n = 0; if (off > 0) t[n++] = '+'; put_int(t + n, off);
                } else {
                    for (const char* c = "xfade st"; *c; ++c) kn[0][j++] = *c;
                    if (off) { kn[0][j++] = ' '; if (off > 0) kn[0][j++] = '+'; j += put_int(kn[0] + j, off); }
                    put_int(t, il_clamp(m[M_XFADE], 0, XFADE_MOST));
                }
                kn[0][j] = 0; name = kn[0];
            } else {
                const int o = il_clamp(m[k == 2u ? (u32)M_OCT1 : (u32)M_OCT2], -OCT_MOST, OCT_MOST);
                name = k == 2u ? "oct 1" : "oct 2";
                u32 n = 0; if (o > 0) t[n++] = '+'; put_int(t + n, o);
            }
            val_put(k, t, on ? KNOB_COLOUR[k] : GREY, 3);
        } else if (view == (u32)VIEW_SAMPLING) {             // v0.33: blue SAMPLE RATE, ochre STEREO CUT, grey the path, red its level
            if (k == 0u) { name = "srate khz"; int st = 95; op1f_param_get(&op1f_card_illusions, ASK_ENGINE, where, P_RATE, &st); rate_text(t, rate_st(st)); u32 j = 0; while (t[j]) ++j; if (j) t[j - 1] = 0; }   // v0.19: "25.0" (the k in the name), as set
            else if (k == 1u) { name = "stereo cut"; const char* f = m[M_FOLD] == FOLD_L ? "l" : m[M_FOLD] == FOLD_R ? "r" : "l+r"; u32 i = 0; for (; f[i]; ++i) t[i] = f[i]; t[i] = 0; }   // v0.19: "l+r"
            else if (k == 2u) { name = "path"; static const char PN[IL_PATHS][5] = {"mic", "comp", "line"}; const char* f = PN[il_clamp(m[M_PATH], 0, IL_PATHS - 1)]; u32 i = 0; for (; f[i]; ++i) t[i] = f[i]; t[i] = 0; }
            else {                                       // v0.33c (Krikor): DRIVE -12..+12, white under 0, red from 0 (the circuit clipping)
                const int l = il_clamp(m[M_DRIVE], -IL_KNOB_LEAST, IL_KNOB_MOST);
                name = "drive db"; u32 n = 0; if (l > 0) t[n++] = '+'; put_int(t + n, l); val_put(k, t, l < 0 ? WHITE : KNOB_COLOUR[3], 3); }
            if (k != 3u) val_put(k, t, KNOB_COLOUR[k], 3);
        } else if (view == (u32)VIEW_EDIT) {                 // v0.33: the drop layer's START, END, LOOP START, LOOP END
            static const char N_EDIT[4][10] = {"start ", "end ", "loop st ", "loop end "};
            static char en[4][16]; u32 j = 0; for (const char* c = N_EDIT[k]; *c; ++c) en[k][j++] = *c;
            en[k][j++] = (char)('1' + dl); en[k][j] = 0; name = en[k];
            pos_value(t, where, dl, field_of(k), m, shift);  // v0.16: a time; in samples with shift
            val_put(k, t, k < 2u || m[mi(dl, F_LOOP)] ? KNOB_COLOUR[k] : GREY, 3);
        } else if (view == (u32)VIEW_SOUND && k == 2u) {      // v0.10: the drop layer's loop crossfade, % of the loop (v0.33b: SOUND's grey knob)
            u32 n = put_int(t, il_clamp(m[M_FADE + dl], 0, 100)); t[n++] = '%'; t[n] = 0;
            {   // v0.11: and its length as render takes it, in ms, on the name line ("fade 1 85ms"; "fade 1 off" without a loop)
                const u32 at = where * 2u + dl, fr = lay_frames[at] ? lay_frames[at] : lay_frames[where * 2u];
                IlLayer L; L.frames = fr; spans_of(m, (u32)MORES, dl, fr, &L);
                L.mode = mode_of(m[vi(dl, V_MODE)]); L.fade = (u32)il_clamp(m[M_FADE + dl], 0, 100);
                u32 xn = fr ? il_xf_len(&L) : 0u; const u32 st = lay_st[lay_frames[at] ? at : where * 2u];
                if (fr && !xn) { const u32 a0 = il_pp_len(&L, 0), a1 = il_pp_len(&L, 1); xn = a0 > a1 ? a0 : a1; }   // v0.25: fwdbwd, the longer turn (each side)
                static char nm[20]; u32 j = 0; for (const char* c = "fade "; *c; ++c) nm[j++] = *c;
                nm[j++] = (char)('1' + dl); nm[j++] = ' ';
                if (!xn) { nm[j++] = 'o'; nm[j++] = 'f'; nm[j++] = 'f'; }
                else { j += put_int(nm + j, (int)il_udiv(xn * st + 500u, 1000u)); nm[j++] = 'm'; nm[j++] = 's'; }
                nm[j] = 0; name = nm;
            }
            val_put(k, t, m[mi(dl, F_LOOP)] ? KNOB_COLOUR[k] : GREY, 3);
        } else if (view == (u32)VIEW_SOUND) {                // v0.33b: blue VOLUME, ochre TUNE (shift: cents), red PLAY MODE (grey FADE above)
            static const char N_SOUND[4][8] = {"volume ", "semi ", "", "mode "};
            static char named[4][16];
            u32 n = 0; for (; N_SOUND[k][n]; ++n) named[k][n] = N_SOUND[k][n];
            named[k][n++] = (char)('1' + dl);
            if (k == 0u) { named[k][n++] = ' '; named[k][n++] = 'd'; named[k][n++] = 'b'; }   // v0.19: "volume 1 db" (the value without its unit)
            if (k == 1u) {                               // v0.19 (Krikor): TUNE's cents on the name line ("semi 1 -15c"; shift held: "fine 1 -15c")
                const int x = il_clamp(m[vi(dl, V_TUNE)], -1200, 1200) + 1250, c = x - 100 * ((x * 5243) >> 19) - 50;   // as tune_text
                if (shift) { named[k][0] = 'f'; named[k][1] = 'i'; named[k][2] = 'n'; named[k][3] = 'e'; }
                if (c || shift) { named[k][n++] = ' '; if (c > 0) named[k][n++] = '+'; n += put_int(named[k] + n, c); named[k][n++] = 'c'; }
            }
            named[k][n] = 0; name = named[k];
            if (k == 0u) { vol_text(t, m[vi(dl, V_VOL)]); if (t[1] != 'i') { u32 j = 0; while (t[j]) ++j; t[j - 2] = 0; } }   // v0.19: "+24" ("-inf" as is)
            else if (k == 1u) { tune_text(t, m[vi(dl, V_TUNE)]); for (u32 j = 0; t[j]; ++j) if (t[j] == 's') { t[j] = 0; break; } }   // v0.19: the semitones ("-12")
            else if (k == 3u) {                          // v0.10: layer 2 without its sample plays layer 1's way
                const int as1 = dl == 1u && lay_frames[where * 2u + 1u] == 0u;
                const char* mn = as1 ? "as 1" : MODE_NAME[mode_index(m[vi(dl, V_MODE)])]; u32 i = 0; for (; mn[i]; ++i) t[i] = mn[i]; t[i] = 0;
            }
            val_put(k, t, KNOB_COLOUR[k], 3);           // v0.19: 4 characters at most: 3x always
        } else if (shift) {                              // v0.33 MAIN with shift: MOD amount, MOD TYPE, WIDTH, OUTPUT
            if (k == 0u) { name = "mod amt"; put_int(t, il_clamp(m[M_MOD], 0, MOD_MOST)); }   // v0.31 (Krikor): "0", not "off"
            else if (k == 1u) { name = "mod type"; const char* mn = MOD_NAME[il_clamp(m[M_MODT], 0, IL_MODS - 1)]; u32 i = 0; for (; mn[i]; ++i) t[i] = mn[i]; t[i] = 0; }
            else if (k == 2u) { name = "width"; const int w = il_clamp(m[M_PAN], 0, PAN_MOST); if (w) put_int(t, w); else { t[0] = 'o'; t[1] = 'f'; t[2] = 'f'; t[3] = 0; } }   // v0.17's AUTO PAN: 0 "off"
            else { name = "output"; u32 n = put_int(t, il_clamp(m[M_OUT], 0, OUT_DB_MOST)); t[n++] = 'd'; t[n++] = 'b'; t[n] = 0; }   // v0.19: "24db"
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
    // v0.33: each page's help line names its clicks, the next page and the way back (80 characters at most)
    const int status_up = status[0] || drop_refused;     // v0.16: the status line takes the band while it shows
    const int armed = erase_armed && erase_armed_slot == where && erase_armed_layer == dl;
    const char* help = 0;
    if (status_up) {}
    else if (armed) centred(canvas, 240, HELP_Y, dl ? "shift + red click again: erase layer 2" : "shift + red click again: erase layer 1", KNOB_COLOUR[3], 1);
    else if (view == (u32)VIEW_SAMPLING)                  // grey: the path (v0.33b); v0.42: the grey click the source (while
                                                          // recording the status line says "recording" over it)
        help = rec_source == (u32)REC_DROP ? "sampling from drop  grey: source  red: drop layer  shift+blue: main"
                                           : "hold a key to record  grey: source  red: drop layer  shift+blue: main";
    else if (view == (u32)VIEW_EDIT) help = dl ? "edit 2  shift+turn: fine  blue: loop on/off  ochre: sound  shift+ochre: main" : "edit 1  shift+turn: fine  blue: loop on/off  ochre: sound  shift+ochre: main";
    else if (view == (u32)VIEW_SOUND) help = dl ? "sound 2  shift+tune: cents  blue: loop on/off  ochre: edit  shift+ochre: main" : "sound 1  shift+tune: cents  blue: loop on/off  ochre: edit  shift+ochre: main";
    else if (view == (u32)VIEW_KEYMAP) {                  // v0.21 (v0.33: ochre the modulation, grey the next page)
        const int kmod = il_clamp(m[M_KMOD], 0, 2);
        help = lay_frames[where * 2u + 1u] == 0u ? "keymap: drop a sample into layer 2 first  grey: vel  shift+grey: main"
             : !m[M_KEYS] ? "keymap off  blue: on  grey: vel  shift+grey: main"
             : kmod == 0 ? "keymap  blue: off  ochre: mod on  shift: offset  grey: vel  shift+grey: main"
             : kmod == 1 ? "keymap  blue: off  ochre: mod off  shift: offset  grey: vel  shift+grey: main"
                         : "keymap  blue: off  ochre: mod follows fade  grey: vel  shift+grey: main";
    }
    else if (view == (u32)VIEW_VEL) help = "vel  blue: mix off/1>2/2>1  shift: return/offset  grey: keymap  shift+grey: main";   // 80 characters at most
    else if (shift) help = "shift  blue: mod amt  ochre: mod type  grey: width  red: output";
    else help = "red: drop layer  shift+red x2: erase  shift+blue/ochre/grey: sampling/edit/map";
    if (help) centred(canvas, 240, HELP_Y, help, GREY, 1);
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
// v0.51: a third picture, kept in the pack's memory: the page as it was last painted whole. While something of the unit's
// stands over the page (a popup), the base clears the picture each frame: the page is then put back from it and only what
// moved is painted, as on a held picture. Its records are the pictures' own, at 2.
enum { PICS = 3, PIC_KEPT = 2, PAGE_W = 480, PAGE_H = 224, PAGE_BYTES = PAGE_W * PAGE_H * 2 };
static unsigned short* page_kept; static u32 skin_back;
static unsigned char fs_lo[PICS][FS_H], fs_hi[PICS][FS_H];        // each picture: the columns changed in a row since it was painted (hi 0: none)
static u32 skin_ready;
static struct { u32 f, acc, ms, notes, e16, level, snd; } sk;   // the step shown (0..95), ms into it, the clock, notes seen, e (1/65536), its level 0..6;
                                                            // v0.19: render's count of sounding blocks last seen
static PgRec pg_rec[PICS][IT_COUNT];
static u32 rec_level[PICS], rec_valid[PICS], rec_sig[PICS];
static int dirty[DIRTY_MOST][4], dirty_n, dirty_all;
static u32 skin_full, skin_held, skin_said, skin_mask;     // frames drawn whole / held, for the log

static void skin_start(void) {
    for (u32 i = 0; i < (u32)(FS_H * FS_W); ++i) fs_box[i] = FS_KEY[i];
    for (u32 p = 0; p < (u32)PICS; ++p) for (u32 y = 0; y < (u32)FS_H; ++y) { fs_lo[p][y] = 255; fs_hi[p][y] = 0; }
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
        for (u32 q = 0; q < (u32)PICS; ++q) { if (x < fs_lo[q][y]) fs_lo[q][y] = (unsigned char)x; if (x + n > fs_hi[q][y]) fs_hi[q][y] = (unsigned char)(x + n); }
    }
    sk.f = f;
}
static int meets(int x0, int y0, int x1, int y1, int a0, int b0, int a1, int b1) { return x0 < a1 && a0 < x1 && y0 < b1 && b0 < y1; }
// the building's pixels in [x0, x1) x [y0, y1) (screen, inside its box) laid down at the level shown
static_assert((int)FS_W * (int)FS_H <= (int)PANE_MOST, "the building's box fits the panes' buffer");
// v0.29 (proposal): each palette index of the box is a ROLE a note level (FS_TAG); the roles' colours are worked out from
// the sound's values (fs_colours) and laid down through it
static unsigned short fs_role[FS_ROLES], fs_role_rec[PICS][FS_ROLES];   // each role's colour now; what each picture shows
// 2026-12-26 (Krikor): the centre in plain Vectrex style, one colour (green phosphor), no glow: each role's colour becomes the
// phosphor colour at its brightness (end of fs_colours)
enum { FS_CORE_R = 210, FS_CORE_G = 255, FS_CORE_B = 200 };
static u32 fs_role_valid[PICS], fs_vkey = 0xffffffffu;
static void fs_blit(void* canvas, int x0, int y0, int x1, int y1) {
    unsigned short pal[FS_PAL];
    { const unsigned char* t = FS_TAG + sk.level * (u32)FS_PAL; for (u32 i = 0; i < (u32)FS_PAL; ++i) pal[i] = fs_role[t[i]]; }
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

// v0.29 (proposal, Krikor 2026-12-20): the centre shows FREQ, RESO, OSC2 DETUNE, LAYER MIX, AUTO PAN (width) and the
// modulation amount / type by its colours and hidden details (black at rest); moving still only with the sound.
//   FREQ (Krikor): the neon sign イリュージョン on the bridge slab, tubes dark at 0, full pink at 99;
//   RESO: up to three ochre rings round the beacon on the taller core (the transmitting wave);
//   OSC2 DETUNE (Krikor): windows on the hall under the sign and more rings on the pyramid, lit in 3 tiers from the ground;
//   LAYER MIX: the capsule columns (rising = layer 1 light lilac, sinking = layer 2 deeper lilac): the other layer's
//   column dims as the mix leans away from it (50: both full); AUTO PAN: the podium's line lit out from the middle
//   (8 segments, 0 = as v0.28); MOD (Krikor): red marks on the right hall's ribs, x ring, - fm, | am, / sync, brighter with the amount;
//   v0.32 (Krikor): the scene lower (graphics/v032), OUTPUT: the sun at the left (IllusionsDrums').
// Values quantized (a few steps each), so an LFO or a turn repaints only when a step changes, and only the boxes of the
// roles whose colour changed (FS_RBOX).
static unsigned short rgb565(int r, int g, int b) {
    r = r < 0 ? 0 : r > 255 ? 255 : r; g = g < 0 ? 0 : g > 255 ? 255 : g; b = b < 0 ? 0 : b > 255 ? 255 : b;
    return (unsigned short)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
static int fs_value(u32 where, u32 i) {                 // Krikor: the values as set (an LFO does not touch the centre)
    int v = 0; op1f_param_get(&op1f_card_illusions, ASK_ENGINE, where, i, &v); return v;
}
static void fs_colours(u32 where) {
    int pan = 0, mod = 0, modt = 0, out = 0;
    op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, M_OUT, &out);   // v0.32: the sun
    op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, M_PAN, &pan);
    op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, M_MOD, &mod);
    op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, M_MODT, &modt);
    const int fq = (il_clamp(fs_value(where, P_FREQ), 0, 99) * 57) >> 9, rq = il_clamp(fs_value(where, P_RESO), 0, 40) >> 2;   // x / 9, x / 4 (no division on the unit)
    const int dq = (il_clamp(fs_value(where, P_DETUNE), 0, 99) * 57) >> 9, mq = (il_clamp(fs_value(where, P_MIX), 0, 100) * 205) >> 11;   // / 9, / 10
    const int pq = ((il_clamp(pan, 0, PAN_MOST) * 8 + 99) * 41) >> 12, aq = (il_clamp(mod, 0, MOD_MOST) * 205) >> 11, tq = il_clamp(modt, 0, IL_MODS - 1);   // ceil(8 pan / 100), / 10 (exact here)
    const int gq = (il_clamp(out, 0, OUT_DB_MOST) + 1) >> 1;  // v0.32: OUTPUT 0..24 dB -> 0..12
    const u32 key = (u32)fq | (u32)rq << 4 | (u32)dq << 8 | (u32)mq << 12 | (u32)pq << 16 | (u32)aq << 20 | (u32)tq << 24 | (u32)gq << 26;
    if (key == fs_vkey) return;
    fs_vkey = key;
    const int L = 256, Lrg = 256;                         // (Krikor: FREQ is on the sign, the building keeps its light)
#define LITC(r, g, b, k) rgb565(((r) * Lrg * (k)) >> 16, ((g) * Lrg * (k)) >> 16, ((b) * L * (k)) >> 16)
    fs_role[FR_BG] = 0;
    fs_role[FR_C1] = LITC(200, 196, 214, 256); fs_role[FR_C2] = LITC(150, 146, 172, 256); fs_role[FR_C3] = LITC(104, 100, 130, 256);
    const int m = mq * 10, kA = m <= 50 ? 256 : 256 - (((m - 50) * 53) >> 4), kB = m >= 50 ? 256 : 256 - (((50 - m) * 53) >> 4);   // 166 / 50 ~ 53 / 16
    fs_role[FR_CAPA] = LITC(226, 220, 242, kA); fs_role[FR_RIMA] = LITC(186, 180, 208, kA);
    fs_role[FR_CAPB] = LITC(170, 162, 228, kB); fs_role[FR_RIMB] = LITC(130, 122, 192, kB);
    fs_role[FR_CAPG] = LITC(232, 232, 238, 256); fs_role[FR_RIMG] = LITC(190, 190, 204, 256);
    fs_role[FR_LIT] = rgb565(255, 214, 130); fs_role[FR_RED] = rgb565(200, 70, 70);
    static const unsigned char BODY[5][3] = {{96, 154, 216}, {221, 162, 96}, {200, 70, 70}, {162, 164, 166}, {150, 90, 220}};
    for (u32 i = 0; i < 5u; ++i) fs_role[FR_BODY0 + i] = rgb565(BODY[i][0], BODY[i][1], BODY[i][2]);
    fs_role[FR_SKIN] = rgb565(236, 230, 222);
    for (int k = 0; k < 3; ++k) {                         // RESO 0..40: ring k from 13 k on, full 13 later
        const int t = il_clamp(((rq * 4 - 13 * k) * 315) >> 4, 0, 256);   // x 256 / 13 ~ 315 / 16
        fs_role[FR_RING1 + k] = rgb565((222 * t) >> 8, (166 * t) >> 8, (96 * t) >> 8);
    }
    {   // FREQ 0..99 (Krikor): the neon sign's tubes, dark at 0, full pink at 99; its panel glows a little with them
        const int t = (fq * 93) >> 2;                       // 0..11 -> 0..255
        fs_role[FR_NEON] = rgb565(72 + (((255 - 72) * t) >> 8), 40 + (((80 - 40) * t) >> 8), 64 + (((176 - 64) * t) >> 8));
        fs_role[FR_NEONOFF] = rgb565(72, 40, 64);           // a tube flickering off (the dakuten)
        fs_role[FR_PANEL] = rgb565(12 + ((36 * t) >> 8), 6 + ((6 * t) >> 8), 14 + ((22 * t) >> 8));
    }
    {   // OSC2 DETUNE 0..99 (Krikor): windows on the hall under the sign, more rings on the pyramid, 3 tiers (from 9, 36, 72)
        const unsigned short win = fs_role[FR_CAPB], ring = fs_role[FR_CAPB];   // (Krikor) oscillator 2's colour: the sinking column's lilac
        fs_role[FR_DW1] = dq >= 1 ? win : 0; fs_role[FR_DW2] = dq >= 4 ? win : 0; fs_role[FR_DW3] = dq >= 8 ? win : 0;
        fs_role[FR_DR1] = dq >= 1 ? ring : 0; fs_role[FR_DR2] = dq >= 4 ? ring : 0; fs_role[FR_DR3] = dq >= 8 ? ring : 0;
    }
    {   // v0.32 (Krikor): OUTPUT 0..24 dB: IllusionsDrums' sun: a grey disc at 0, gold to red, short rays from 4 dB, long ones from 14
        const int t = gq * 21;                              // 0..12 -> 0..252
        const int r = 255 - ((22 * t) >> 8), g = 214 - ((166 * t) >> 8), b = 130 - ((106 * t) >> 8);
        fs_role[FR_SUN] = gq ? rgb565(r, g, b) : fs_role[FR_C3];
        const int k1 = il_clamp((gq - 1) * 64, 0, 256), k2 = il_clamp((gq - 6) * 43, 0, 256);
        fs_role[FR_RAY1] = LITC(r, g, b, k1); fs_role[FR_RAY2] = LITC(r, g, b, k2);
    }
    for (int k = 0; k < 8; ++k) fs_role[FR_W0 + k] = k < pq ? LITC(226, 228, 236, 256) : fs_role[FR_C3];
    const int ka = aq ? 80 + ((aq * 282) >> 4) : 0;   // 80 + 17.6 aq
    const unsigned short red = rgb565((229 * ka) >> 8, (40 * ka) >> 8, (23 * ka) >> 8);
    const unsigned short rib = fs_role[FR_C3];              // (Krikor) on the left hall's ribs: x ring, - fm, | am, / sync
    fs_role[FR_MODC] = aq ? red : rib;                      // the mark's centre and sides sit on a rib: rib-coloured at rest
    fs_role[FR_MODH] = aq && tq == IL_MOD_FM ? red : rib; fs_role[FR_MODV] = tq == IL_MOD_AM ? red : 0;
    fs_role[FR_MODD] = tq == IL_MOD_RING || tq == IL_MOD_SYNC ? red : 0; fs_role[FR_MODA] = tq == IL_MOD_RING ? red : 0;
    for (u32 r = 0; r < (u32)FS_ROLES; ++r) {             // 2026-12-26 (Krikor): one colour, each role at its brightness
        const unsigned c = fs_role[r];
        const int R = (int)(c >> 11) << 3, G = (int)((c >> 5) & 63u) << 2, B = (int)(c & 31u) << 3;
        const int m = R > G ? (R > B ? R : B) : (G > B ? G : B), mb = (m * 320) >> 8 > 255 ? 255 : (m * 320) >> 8;   // x 1.25: the line's core
        fs_role[r] = m ? rgb565((FS_CORE_R * mb) >> 8, (FS_CORE_G * mb) >> 8, (FS_CORE_B * mb) >> 8) : 0;
    }
#undef LITC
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
    k = sig_mix(k, tl_on);                                 // the title
    k = sig_mix(k, imports_done); k = sig_mix(k, (u32)loop_view); k = sig_mix(k, zoom_knob);
    k = sig_mix(k, drop_target); k = sig_mix(k, (u32)drop_refused); k = sig_mix(k, pool ? 1u : 0u); k = sig_mix(k, said_memory);
    k = sig_mix(k, job.kind); k = sig_mix(k, job.pos); k = sig_mix(k, job.frames);
    k = sig_mix(k, erase_armed); k = sig_mix(k, erase_armed_slot); k = sig_mix(k, erase_armed_layer);
    { int on = 0; op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, M_KEYS, &on);   // v0.22: the lit keys (keys on only)
      if (on && lay_frames[where * 2u + 1u]) for (u32 i = 0; i < 8u; ++i) k = sig_mix(k, lit_note[where & 7u][i]); }
    {   int von = 0;                                         // v0.30: the bar under VEL (a vel page on): the lit velocities
        for (u32 pg = (u32)KP_MIX; pg < (u32)KPAGES; ++pg) { int o = 0; op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, vm(pg, VF_ON), &o); von |= o != 0; }
        if (von) for (u32 i = 0; i < 8u; ++i) k = sig_mix(k, lit_vel[where & 7u][i]); }
    for (u32 i = 0; i < sizeof status && status[i]; ++i) k = sig_mix(k, (u32)(unsigned char)status[i]);
    k = sig_mix(k, rec_source); k = sig_mix(k, rec_state); k = sig_mix(k, rec_slot);   // v0.42: the sampling row
    if (rec_state) k = sig_mix(k, rec_wr);
    if (rec_source) { k = sig_mix(k, (u32)meter_db); if (rec_source == (u32)REC_EXT) k = sig_mix(k, IL_INPUT_KIND); }
    return k;
}

// a rect of the picture to the kept one (keep) or back. A picture: 480 columns of 256 pixels, x = 479 first; the kept one 224 a column
static void page_move(unsigned short* pic, int x0, int y0, int x1, int y1, u32 keep) {
    x0 = x0 < 0 ? 0 : x0; y0 = y0 < 0 ? 0 : y0 & ~1; x1 = x1 > (int)PAGE_W ? (int)PAGE_W : x1; y1 = y1 > (int)PAGE_H ? (int)PAGE_H : (y1 + 1) & ~1;
    if (x1 <= x0 || y1 <= y0) return;
    const u32 n = (u32)(y1 - y0) >> 1;                     // two pixels a word
    for (int x = x0; x < x1; ++x) {
        u32* a = (u32*)(pic + ((int)PAGE_W - 1 - x) * 256 + y0); u32* k = (u32*)(page_kept + x * (int)PAGE_H + y0);
        u32* d = keep ? k : a; const u32* s = keep ? a : k;
#ifdef __bfin__
        u32 w;
        __asm__ __volatile__("I0 = %1; %2 = [I0++];\n\tLSETUP (1f, 1f) LC0 = %3;\n1:\tMNOP || [%0++] = %2 || %2 = [I0++];" : "+&a"(d), "+&a"(s), "=&d"(w) : "a"(n) : "I0", "LC0", "LT0", "LB0", "ASTAT", "memory");
#else
        for (u32 i = 0; i < n; ++i) d[i] = s[i];
#endif
    }
}
static void rec_copy(u32 to, u32 from) {                   // what a picture shows: its records
    for (u32 i = 0; i < (u32)IT_COUNT; ++i) pg_rec[to][i] = pg_rec[from][i];
    for (u32 y = 0; y < (u32)FS_H; ++y) { fs_lo[to][y] = fs_lo[from][y]; fs_hi[to][y] = fs_hi[from][y]; }
    for (u32 r = 0; r < (u32)FS_ROLES; ++r) fs_role_rec[to][r] = fs_role_rec[from][r];
    fs_role_valid[to] = fs_role_valid[from]; rec_level[to] = rec_level[from]; rec_sig[to] = rec_sig[from]; rec_valid[to] = rec_valid[from];
    tl_rec_n[to] = tl_rec_n[from]; tl_rec_st[to] = tl_rec_st[from];
}
static void skin_frame(const Op1fFrame* now, u32 where, u32 how) {
    if (!skin_ready) skin_start();
    void* canvas = now->canvas;
    op1f_page_hold(&op1f_card_illusions, 0);
    const u32 pic = op1f_frame_picture(now) & 1u;
    const u32 asked = op1f_frame_held(now) && rec_valid[pic];
    skin_step(now, where);
    const u32 keep = !asked && page_kept && ((unsigned long)canvas & 3ul) == 0ul, back = keep && rec_valid[PIC_KEPT];   // v0.51: a cleared picture: the kept page put back first
    if (back) { page_move((unsigned short*)canvas, 0, 0, PAGE_W, PAGE_H, 0); rec_copy(pic, PIC_KEPT); }
    const u32 held = asked || back;
    fs_colours(where);                                     // v0.29
    title_step(now->ms, where);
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
        if (rec_level[pic] != sk.level) dirty_add(FS_X + FS_NOTE_X0, FS_Y + FS_NOTE_Y0, FS_X + FS_NOTE_X1, FS_Y + FS_NOTE_Y1);   // the note part
        {   // v0.29: the roles whose colour changed since this picture: their boxes (one rect round them all)
            int x0 = 255, y0 = 255, x1 = 0, y1 = 0;
            for (u32 r = 0; r < (u32)FS_ROLES; ++r) {
                if (fs_role_valid[pic] && fs_role_rec[pic][r] == fs_role[r]) continue;
                const unsigned char* q = FS_RBOX + 4u * r;
                if (q[2] <= q[0]) continue;
                x0 = q[0] < x0 ? q[0] : x0; y0 = q[1] < y0 ? q[1] : y0; x1 = q[2] > x1 ? q[2] : x1; y1 = q[3] > y1 ? q[3] : y1;
            }
            if (x1 > x0) dirty_add(FS_X + x0, FS_Y + y0, FS_X + x1, FS_Y + y1);
        }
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
        if (back) ++skin_back; else ++skin_held;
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
    const u32 letters = title_update(canvas, pic, mask & (1u << IT_PANE0));     // 2026-12-26: the title's step
    // a part not repainted keeps its record; one repainted takes what was painted (the second pass)
    rec_level[pic] = sk.level;
    for (u32 r = 0; r < (u32)FS_ROLES; ++r) fs_role_rec[pic][r] = fs_role[r];   // v0.29
    fs_role_valid[pic] = 1;
    rec_valid[pic] = 1; rec_sig[pic] = sig;
    if (keep) {                                           // v0.51: what this frame painted, to the kept page
        if (dirty_all) page_move((unsigned short*)canvas, 0, 0, PAGE_W, PAGE_H, 1);
        else {
            for (int d = 0; d < dirty_n; ++d) page_move((unsigned short*)canvas, dirty[d][0], dirty[d][1], dirty[d][2], dirty[d][3], 1);
            if (letters) page_move((unsigned short*)canvas, WAVE_X + TL_X, WAVE1_Y + TL_DY + TL_Y, WAVE_X + TL_X + TL_W, WAVE1_Y + TL_DY + TL_Y + TL_H, 1);
        }
        rec_copy(PIC_KEPT, pic);
    }
}

// LOOP: the knobs move layer 1's loop start and end and layer 2's; EDIT: the layers' start and end. Without shift a page
// (256 frames) a step, with shift a frame a step; faster turns take bigger steps.
// v0.25 (Krikor): a loop point turned a page at a time (not zoomed) lands on the nearest frame within half a page where
// the wave turns (a peak or a trough; a flat top or bottom: its middle). There a fwdbwd turn has no corner, a FWD / BWD
// jump starts or ends on a still part of the wave, and the turn crossfade does not cancel the wave. None there: the page
// step as it is. Zoomed (shift: a frame a step): never, so a point can still be put anywhere.
static u32 snap_turn(const u8* d, u32 ch, u32 n, u32 t) {
    if (!d || n < 3u || t >= n) return t;
    const u32 R = 128u;
    u32 i = t > R + 64u ? t - R - 64u : 1u;
    const u32 b = t + R + 64u < n - 2u ? t + R + 64u : n - 2u;
    u32 best = t, bd = R + 1u;
    while (i <= b) {
        u32 j = i; const u8 c = d[i * ch];
        while (j + 1u < n && d[(j + 1u) * ch] == c) ++j;   // the run of equal codes i..j
        if (j + 1u < n) {
            const u8 l = d[(i - 1u) * ch], r = d[(j + 1u) * ch];
            if ((l < c && r < c) || (l > c && r > c)) {
                const u32 k = (i + j) >> 1, dist = k > t ? k - t : t - k;
                if (dist <= R && dist < bd) { bd = dist; best = k; }
            }
        }
        i = j + 1u;
    }
    return best;
}
static int steps_of(int turned_by) { return turned_by >= 0 ? turned_by >> 10 : -((-turned_by) >> 10); }   // / TURN_STEP (1024)
// v0.33: a more value moved by detents and held to its range
static void more_add(u32 where, u32 at, int by, int lo, int hi) {
    int v = 0;
    if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, at, &v) != 0) return;
    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, at, il_clamp(v + by, lo, hi));
}
static int more_of(u32 where, u32 at) { int v = 0; if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, at, &v) != 0) v = 0; return v; }
// a knob's whole detents since the last frame (fine: the turns with shift), taken
static int detents_of(u32 k, u32 fine) {
    volatile int* t = fine ? turned_fine : turned; int* used = fine ? turned_fine_used : turned_used;
    const int d = steps_of(t[k] - used[k]);
    used[k] += d * TURN_STEP;
    return d;
}
static u32 clicks_new(u32 i) { const u32 n = ui_clicks[i] - ui_clicks_used[i]; ui_clicks_used[i] = ui_clicks[i]; return n; }
// v0.33 (Krikor): VEL, one page for vel mix / vel det / vel mod with ONE curve (SPLIT, XFADE, RETURN). The sound keeps the
// three pages' more values (the render unchanged): the page writes the shared curve into all three; DETUNE and MOD AMT
// at 0 are off (their page's "on" follows the amount); the blue click sets MIX off / 1>2 / 2>1 (vel mix's on and way).
// A sound saved with three curves shows vel mix's; the page puts it into det / mod when it opens.
static void vel_share(u32 where, u32 field, int v) {
    for (u32 p = (u32)KP_MIX; p < (u32)KPAGES; ++p) op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, vm(p, field), v);
}
static void vel_open(u32 where) {
    static const u32 SHARED[2] = {VF_SPLIT, VF_XFADE};         // v0.34: each page keeps its own RETURN
    for (u32 i = 0; i < 2u; ++i) vel_share(where, SHARED[i], more_of(where, vm(KP_MIX, SHARED[i])));
    for (u32 p = (u32)KP_DET; p < (u32)KPAGES; ++p) op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, vm(p, VF_ON), more_of(where, vm(p, VF_GREY)) != 0 ? 1 : 0);
}
static void apply_sound(u32 where);
static u32 ui_seen_view = VIEW_NONE, ui_seen_where = 8;
static void apply_views(u32 where) {
    const u32 view = (u32)loop_view, dl = drop_target & 1u;
    if (view == (u32)VIEW_VEL && (ui_seen_view != (u32)VIEW_VEL || ui_seen_where != where)) vel_open(where);
    ui_seen_view = view; ui_seen_where = where;
    if (view == (u32)VIEW_SAMPLING) {                       // blue SAMPLE RATE (the unit's own value, set by the pack), ochre STEREO
        for (u32 k = 0; k < 4u; ++k) {                      // CUT, red DRIVE, all for the next Drop; shift: the same
            const int d = detents_of(k, 0) + detents_of(k, 1);
            if (!d) continue;
            const int a = d < 0 ? -d : d;
            if (k == 0u) {                                  // clockwise: a higher rate (v0.15); faster turns: 4 a detent
                int st = 95; op1f_param_get(&op1f_card_illusions, ASK_ENGINE, where, P_RATE, &st);
                op1f_param_set(&op1f_card_illusions, ASK_ENGINE, where, P_RATE, il_clamp(st + d * (a >= 3 ? 4 : 1), 30, 99));
            }
            else if (k == 1u) more_add(where, M_FOLD, d, FOLD_MIX, FOLD_R);
            else if (k == 2u) more_add(where, M_PATH, d, 0, IL_PATHS - 1);   // v0.33: mic, comp, line
            else more_add(where, M_DRIVE, d, -IL_KNOB_LEAST, IL_KNOB_MOST);   // v0.33c: one drive for the three paths (v0.33f: -12..+18)
        }
        return;
    }
    if (view == (u32)VIEW_EDIT || view == (u32)VIEW_SOUND) {   // the drop layer's: a blue click turns its loop on / off
        if (clicks_new(UC_LOOP) & 1u) { const int on = more_of(where, mi(dl, F_LOOP)); op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, mi(dl, F_LOOP), on ? 0 : 1); }
    }
    if (view == (u32)VIEW_SOUND) { apply_sound(where); return; }
    if (view == (u32)VIEW_EDIT) {                           // blue START, ochre END, grey LOOP START, red LOOP END
        for (u32 k = 0; k < 4u; ++k)
            for (u32 fine = 0; fine < 2u; ++fine) {
                const int detents = detents_of(k, fine);
                if (!detents) continue;
                const int a = detents < 0 ? -detents : detents;
                const u32 field = field_of(k), at = mi(dl, field);
                int page = 0, part = 0;
                if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, at, &page) != 0) continue;
                op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, at + 1u, &part);
                const int speed = a >= 3 ? 16 : (a == 2 ? 4 : 1);
                const u32 frames = lay_frames[where * 2u + dl];
                const int last = frames ? (int)frames - 1 : 4095 * 256 + 255;
                int p = il_clamp(page * 256 + part, 0, last);      // an end left past the layer's end starts from its last frame
                p = il_clamp(p + detents * speed * (fine ? 1 : 256), 0, last);
                if (k >= 2u && !fine && frames && pool)            // v0.25: loop points snapped to where the wave turns
                    p = (int)snap_turn(region(where, dl) + (u32)HEAD, lay_stereo[where * 2u + dl] + 1u, frames, (u32)p);
                op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, at, p >> 8);
                op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, at + 1u, p & 255);
            }
        return;
    }
    if (view == (u32)VIEW_KEYMAP) {                         // v0.21's keymap: blue click on / off, ochre click the modulation (v0.33)
        if (clicks_new(UC_KEYS) & 1u) op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, M_KEYS, more_of(where, M_KEYS) ? 0 : 1);
        if (const u32 n = clicks_new(UC_KMOD)) {            // on -> off -> follows the fade -> on
            u32 r = (u32)il_clamp(more_of(where, M_KMOD), 0, 2) + n; while (r >= 3u) r -= 3u;   // (no division: the unit links no __umodsi3)
            op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, M_KMOD, (int)r);
        }
        for (u32 k = 0; k < 4u; ++k)                        // blue SPLIT, ochre XFADE (shift: OFFSET), grey OCT 1, red OCT 2
            for (u32 fine = 0; fine < 2u; ++fine) {
                const int d = detents_of(k, fine);
                if (!d) continue;
                const int a = d < 0 ? -d : d;
                if (k == 0u) more_add(where, M_SPLIT, d * (a >= 3 ? 4 : 1), 0, 127);   // faster turns: 4 a detent
                else if (k == 1u && fine) more_add(where, M_XOFF, d, -XOFF_MOST, XOFF_MOST);
                else if (k == 1u) more_add(where, M_XFADE, d * (a >= 3 ? 2 : 1), 0, XFADE_MOST);
                else more_add(where, k == 2u ? (u32)M_OCT1 : (u32)M_OCT2, d, -OCT_MOST, OCT_MOST);
            }
        return;
    }
    if (view == (u32)VIEW_VEL) {                            // v0.34: blue SPLIT, ochre XFADE, grey DETUNE, red MOD AMT; shift: mix RETURN, OFFSET, det RETURN, mod RETURN
        if (const u32 n = clicks_new(UC_VMIX)) {            // MIX off -> 1>2 -> 2>1 -> off
            u32 s = more_of(where, vm(KP_MIX, VF_ON)) ? (more_of(where, vm(KP_MIX, VF_GREY)) ? 2u : 1u) : 0u;
            s += n; while (s >= 3u) s -= 3u;
            op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, vm(KP_MIX, VF_ON), s ? 1 : 0);
            if (s) op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, vm(KP_MIX, VF_GREY), s == 2u ? 1 : 0);
        }
        for (u32 k = 0; k < 4u; ++k)
            for (u32 fine = 0; fine < 2u; ++fine) {
                const int d = detents_of(k, fine);
                if (!d) continue;
                const int a = d < 0 ? -d : d, step = a >= 3 ? 4 : 1;   // v0.23's steps
                if (fine && k == 1u) { more_add(where, M_VOFF, d * step, -VOFF_MOST, VOFF_MOST); continue; }   // v0.34: OFFSET
                if (fine) {                                 // v0.34: each page's own RETURN (blue vel mix, grey vel det, red vel mod)
                    const u32 at = vm(k == 0u ? (u32)KP_MIX : k == 2u ? (u32)KP_DET : (u32)KP_MOD, VF_RET);
                    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, at, il_clamp(more_of(where, at) + d * step, 0, 127));
                    continue;
                }
                if (k >= 2u) {                              // the amount: grey DETUNE, red MOD AMT (v0.34); 0 = off
                    const u32 p = k == 3u ? (u32)KP_MOD : (u32)KP_DET; const int most = k == 3u ? VMOD_MOST : VDET_MOST;
                    const int v = il_clamp(more_of(where, vm(p, VF_GREY)) + d * (a >= 3 ? 4 : 1), -most, most);
                    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, vm(p, VF_GREY), v);
                    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, vm(p, VF_ON), v != 0 ? 1 : 0);
                    continue;
                }
                const u32 f = k == 0u ? (u32)VF_SPLIT : (u32)VF_XFADE;
                vel_share(where, f, il_clamp(more_of(where, vm(KP_MIX, f)) + d * step, 0, 127));
            }
    }
}

// v0.33 SOUND (EDIT WS, page 2), the drop layer (v0.33b, Krikor): blue VOLUME, ochre TUNE (a semitone a detent; with shift a cent
// a detent), grey the loop's FADE (0..100 % of the loop; faster turns 5, with shift 1), red PLAY MODE. (v0.4-v0.32: the main view with shift.)
static u32 said_shift, said_turns_at, said_turns, said_turns_shift;
static void apply_sound(u32 where) {
    const u32 layer = drop_target & 1u;
    for (u32 k = 0; k < 4u; ++k)
        for (u32 fine = 0; fine < 2u; ++fine) {
            const int detents = detents_of(k, fine);
            if (!detents) continue;
            if (k == 2u) { const int a = detents < 0 ? -detents : detents; more_add(where, (u32)M_FADE + layer, detents * (a >= 3 && !fine ? 5 : 1), 0, 100); continue; }   // v0.10's steps
            const u32 at = vi(layer, k == 1u ? (u32)V_TUNE : k == 0u ? (u32)V_VOL : (u32)V_MODE);
            int v = 0;
            const int got = op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, at, &v);
            if (got != 0) { if (said_shift < 200u) { said_shift = said_shift + 1u; op1f_log(2, LOG_FILE, __LINE__, "illusions: sound page: value %u of synth %u not read (%d)", at, where + 1u, got); } continue; }
            const int was = v;
            if (k == 0u) v = il_clamp(v + detents, 0, 73);
            else if (k == 1u) v = il_clamp(v + (fine ? 1 : 100) * detents, -1200, 1200);
            else if (layer == 1u && lay_frames[where * 2u + 1u] == 0u) continue;   // v0.10: layer 2 without its sample plays layer 1's way
            else v = il_clamp(mode_index(v) + detents, 0, N_MODES - 1);
            const int set = op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, at, v);
            int back = -9999; op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, at, &back);
            if (said_shift < 200u) {                          // v0.5: each change said (Krikor saw VOLUME not move in v0.4)
                said_shift = said_shift + 1u;
                op1f_log(3, LOG_FILE, __LINE__, "illusions: sound page: synth %u %s %u: %d detent(s), %d -> %d (set %d, read back %d)", where + 1u,
                         k == 0u ? "volume" : k == 1u ? (fine ? "tune fine" : "tune") : "mode", layer + 1u, detents, was, v, set, back);
            }
        }
}

// v0.33 (Krikor): MAIN with shift, played live: blue MOD amount (0..100), ochre MOD TYPE (ring, fm, am, sync: a detent a
// type), grey WIDTH (v0.17's AUTO PAN renamed, 0 off..100), red OUTPUT (0..+24 dB, a dB a detent). Amount and WIDTH: a
// step a detent, faster turns 5 (v0.17 / v0.18's).
static void apply_main_shift(u32 where) {
    for (u32 k = 0; k < 4u; ++k) {
        const int d = steps_of(turned_shift[k] - turned_shift_used[k]);
        if (!d) continue;
        turned_shift_used[k] += d * TURN_STEP;
        const int fast = d > 1 || d < -1 ? 5 * d : d;
        if (k == 0u) more_add(where, M_MOD, fast, 0, MOD_MOST);
        else if (k == 1u) more_add(where, M_MODT, d, 0, IL_MODS - 1);
        else if (k == 2u) more_add(where, M_PAN, fast, 0, PAN_MOST);
        else more_add(where, M_OUT, d, 0, OUT_DB_MOST);
    }
}
// v0.4: erase: the first shift + red click (v0.33, any page; v0.4-v0.32: shift + grey on the main view) arms it, a second
// within ERASE_WINDOW frames (same sound, same layer) erases. The sound forgets the layer's file (its id 0); the file stays.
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
    int id = 0, kind = 0;
    op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, layer ? M_ID2 : M_ID1, &id);
    op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, layer ? M_KIND2 : M_KIND1, &kind);
    if (job.kind != JOB_NONE && job.slot == where && job.layer == layer) { job.kind = JOB_NONE; say(""); }   // its load or import stops
    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, layer ? M_ID2 : M_ID1, 0);
    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, layer ? M_KIND2 : M_KIND1, 0);   // v0.40
    // v0.5 (Krikor): everything of the layer back to its start: loop off, loop start / end, start / end, VOLUME, TUNE, MODE (v0.10: fade)
    static const int STARTS[PER_LAYER - 1] = {0, 0, 0, 4095, 255, 0, 0, 4095, 255};          // F_LOOP .. F_END + 1 (recipe's)
    for (u32 f = 0; f < (u32)F_FILE; ++f) op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, mi(layer, f), STARTS[f]);
    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, vi(layer, V_VOL), 49);
    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, vi(layer, V_TUNE), 0);
    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, vi(layer, V_MODE), IL_FWD);
    op1f_more_set(&op1f_card_illusions, ASK_ENGINE, where, (u32)M_FADE + layer, 0);   // v0.10
    layer_off(at); have[at].valid = 0;
    if (id > 0) { char name[16]; if (kind) ill_name(name, (u32)id); else file_name(name, (u32)id);
                  op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u layer %u erased, its values back to their starts (its file %s: %s)", where + 1u, layer + 1u, name,
                           kind && temps_has((u32)id) ? "temporary, erased once no sound uses it" : "stays in its folder"); }
    else op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u layer %u erased, its values back to their starts (it had no file)", where + 1u, layer + 1u);
}

static struct { u32 stood, refusal_said; } page;

// ---------------------------------------------------------------- v0.20: the factory presets (option A)
// A bundled sound (recipe "sounds") may hold only the unit's own members, never op1f_more, so a factory sound carries a
// code in value 6 ("preset", no knob turns it: shift + ochre is TUNE's) and the preset's more values and layers are in
// the pack (illusions_presets.h). A sound loaded with a code gets them here when all its more values are at their starts
// (a sound of its own is never touched). The code goes back to 0 once the values have held for PRESET_HOLD frames, so
// a sound saved from it is an ordinary sound (codes are 32001..32767: a lower value 6, an older sound's leftover
// knob word, is never touched); until then a load that comes after them (the base puts a loaded sound's
// more values in place on its own frame) is met by setting them again. A sound with a code and values of its own has
// its code put back to 0 after PRESET_GIVE_UP frames, untouched otherwise. The layers' ids (0xffc1..) are read from the
// pack's table by step_job, not from files.
enum { PRESET_HOLD = 30, PRESET_GIVE_UP = 60, PRESET_CODE_LOW = 32001 };   // frames (~0.5 s, ~1 s); codes 32001..32767 only
static u32 preset_held[SLOTS], preset_wait[SLOTS], presets_applied, presets_refused;
static const IlPreset* preset_of(int code) {
    for (u32 i = 0; i < (u32)IL_PRESET_COUNT; ++i) if (IL_PRESET[i].code == code && code > 0) return &IL_PRESET[i];
    return 0;
}
static void apply_presets(u32 riding) {
    for (u32 slot = 0; slot < (u32)SLOTS; ++slot) {
        int code = 0;
        if (!(riding & (1u << slot)) || op1f_param_get(&op1f_card_illusions, ASK_ENGINE, slot, P_PRESET, &code) != 0 || code < (int)PRESET_CODE_LOW) {
            preset_held[slot] = preset_wait[slot] = 0; continue;   // no code (or an old sound's leftover word): never touched
        }
        const IlPreset* pr = preset_of(code);
        if (!pr) {                                                // a code of no preset of this version: nothing to give
            if (++preset_wait[slot] >= (u32)PRESET_GIVE_UP) {
                op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u: preset code %d is no factory preset of this version: set back to 0", slot + 1u, code);
                op1f_param_set(&op1f_card_illusions, ASK_ENGINE, slot, P_PRESET, 0); preset_wait[slot] = 0;
            }
            continue;
        }
        u32 at_start = 1, at_preset = 1, ok = 1;
        for (u32 i = 0; i < (u32)MORES; ++i) {
            int v = 0;
            if (op1f_more_get(&op1f_card_illusions, ASK_ENGINE, slot, i, &v) != 0) { ok = 0; break; }
            if (v != IL_MORE_START[i]) at_start = 0;
            if (v != pr->more[i]) at_preset = 0;
        }
        if (!ok) continue;
        if (at_preset) {
            preset_wait[slot] = 0;
            if (++preset_held[slot] >= (u32)PRESET_HOLD) {
                op1f_param_set(&op1f_card_illusions, ASK_ENGINE, slot, P_PRESET, 0);
                op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u: factory preset '%s' in place (code %d set back to 0)", slot + 1u, pr->name, code);
                preset_held[slot] = 0;
            }
            continue;
        }
        preset_held[slot] = 0;
        if (at_start) {
            for (u32 i = 0; i < (u32)MORES; ++i) op1f_more_set(&op1f_card_illusions, ASK_ENGINE, slot, i, pr->more[i]);
            presets_applied = presets_applied + 1u; preset_wait[slot] = 0;
            op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u: factory preset '%s' given (code %d)", slot + 1u, pr->name, code);
            continue;
        }
        if (++preset_wait[slot] >= (u32)PRESET_GIVE_UP) {        // the sound has values of its own: never overwritten
            op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u: preset code %d left aside, the sound has values of its own: set back to 0", slot + 1u, code);
            op1f_param_set(&op1f_card_illusions, ASK_ENGINE, slot, P_PRESET, 0);
            presets_refused = presets_refused + 1u; preset_wait[slot] = 0;
        }
    }
}

// ---------------------------------------------------------------- v0.40: the layer files' life (PLAN_v040 rounds 6-11, Krikor)
// The base's keeps reports (a keeps ask, key illusions_files in synth sounds; no value of ours is ever set: option B):
//   LOADED (a sound put on a slot: a preview in the sound list or a real load) and ENGINE (the slot moved to another
//   engine): the slot's previous sound is gone, so the temporary files no slot uses are erased (Krikor: a preview erases
//   them as the unit's own previews replace the slot's sound); the loaded sound's layers are copied once it stays: the
//   sound list (screen 45, PROGRESS ec) closed with it on the slot, or a load with the list not shown.
//   SAVED (a save of the slot; never sent with a LOADED, PROGRESS ed): the slot's temporary files move into a layer
//   folder under the same number (the saved sound names them), then the temporary files no slot uses are erased.
//   START / DROPPED (the start): the temporary files no slot uses are erased.
// changed() runs on the display thread before the frame functions: it only marks; the frame does the work.
enum { ASK_KEEPS = 3, LIST_SCREEN = 45, FILES_SETTLE = 120, SAVE_GIVE_UP = 600, ERASE_A_FRAME = 8 };
static volatile u32 kept_told[SLOTS];                      // a bit for each OP1F_KEPT_* told, per synth slot
static u32 fl_copy, fl_save, fl_erase, fl_start_seen, fl_ready_at, fl_save_wait[SLOTS], fl_hello;
static char names_buf[NAMES_ROOM];
extern "C" void illusions_changed(unsigned where, unsigned which, unsigned how) OP1F_NAMED("illusions_changed");
extern "C" void illusions_changed(unsigned where, unsigned which, unsigned how) {
    if (where != (unsigned)OP1F_KEEP_SYNTH || which >= (unsigned)SLOTS || how > 31u) return;
    kept_told[which] |= 1u << how;
}
// v0.53 (Krikor): the guard: a saved preset's name stays taken after the disk mode, so that no later save of the day is written over it.
static int same_text(const char* a, const char* b);          // (both stand further down)
static void put_text(char* t, u32* k, const char* s);
#define CARD (&op1f_card_illusions)
#include "il2_guard.h"
static void files_told(const Op1fFrame* now) {
    const u32 riding = op1f_riding(&op1f_card_illusions, ASK_ENGINE), list = now->screen == (u32)LIST_SCREEN;
    for (u32 s = 0; s < (u32)SLOTS; ++s) {
        const u32 t = kept_told[s];
        if (!t) continue;
        kept_told[s] = 0;
        const u32 bit = 1u << s, rides = (riding >> s) & 1u;
        if (t & ((1u << OP1F_KEPT_START) | (1u << OP1F_KEPT_DROPPED))) { fl_start_seen = 1; fl_erase = 1; }
        if (t & (1u << OP1F_KEPT_LOADED)) {
            fl_erase = 1; fl_copy |= bit; fl_save &= ~bit;
            if (!list) op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u: a sound loaded (riding illusions %s), frame %u", s + 1u, rides ? "yes" : "no", frame_count);
        }
        if (t & (1u << OP1F_KEPT_ENGINE)) {
            fl_erase = 1; fl_save &= ~bit;
            if (!list) op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u: its engine changed (riding illusions %s), frame %u", s + 1u, rides ? "yes" : "no", frame_count);
        }
        if (t & (1u << OP1F_KEPT_SAVED)) {
            fl_erase = 1;
            if (rides) { fl_save |= bit; fl_save_wait[s] = 0; gd_saved(); }
            op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u saved (riding illusions %s), frame %u", s + 1u, rides ? "yes" : "no", frame_count);
        }
    }
}
// Every name of a folder (op1f_list: the disk mode's filter), counted; the highest ill_ number; illusionstemp's files.
// v0.41: ill_max is never lowered (a number once given is not given again), and the last number given is read back from
// illusionstemp/temp_list.txt at the start.
static int same_text(const char* a, const char* b) { while (*b) { if (*a != *b) return 0; ++a; ++b; } return *a == 0; }
static u32 last_given(void) {                              // the number after "last number given: " in temp_list.txt, or 0
    const int n = op1f_read(&op1f_card_illusions, FOLDER_TEMP, LIST_NAME, names_buf, (u32)NAMES_ROOM - 1u);
    if (n <= 0) return 0;
    names_buf[n] = 0;
    for (int i = 0; i < n; ++i) {
        u32 k = 0; while (LAST_TAG[k] && names_buf[i + (int)k] == LAST_TAG[k]) ++k;
        if (LAST_TAG[k]) continue;
        u32 v = 0, d = 0; const char* q = names_buf + i + (int)k;
        while (*q >= '0' && *q <= '9' && d < 6u) { v = v * 10u + (u32)(*q - '0'); ++q; ++d; }
        return d && v <= (u32)ILL_MOST ? v : 0u;
    }
    return 0;
}
static void files_scan(void) {
    temps_n = 0; fl_note = 0;
    u32 all = 0;
    for (u32 f = 0; f < (u32)FOLDERS; ++f) {
        const int n = op1f_list(&op1f_card_illusions, f, names_buf, (u32)NAMES_ROOM);
        if (n < 0) { fl_count[f] = 0; op1f_log(2, LOG_FILE, __LINE__, "illusions: folder %u not listed (%d)", f + 1u, n); continue; }
        fl_count[f] = (u32)n; all += (u32)n;
        const char* p = names_buf;
        for (int i = 0; i < n; ++i) {
            const int k = ill_number(p);
            if (k > 0) { if ((u32)k > ill_max) ill_max = (u32)k; if (f == (u32)FOLDER_TEMP) temps_add((u32)k); }
            if (f == (u32)FOLDER_NOTE && same_text(p, NOTE_NAME)) fl_note = 1;
            while (*p) ++p;
            ++p;
        }
    }
    const u32 last = last_given();
    if (last > ill_max) ill_max = last;
    fl_scanned = 1; fl_list_dirty = 1; fl_note_dirty = 1;    // v0.41: the list (with the last number) and the note written again
    op1f_log(3, LOG_FILE, __LINE__, "illusions: " IL_BUILD " layer files: %u file(s) in the 3 folders (illusions %u, illusions_2 %u, illusionstemp %u: %u temporary), last number given %u (temp_list.txt says %u)",
             all, fl_count[0], fl_count[1], fl_count[2], temps_n, ill_max, last);
}
static u32 slot_uses(u32 riding, u32 n) {                 // a bit for each slot riding illusions whose layer is ill_ number n
    u32 m = 0;
    for (u32 s = 0; s < (u32)SLOTS; ++s) {
        if (!((riding >> s) & 1u)) continue;
        for (u32 l = 0; l < (u32)LAYERS; ++l) {
            int id = 0, kind = 0;
            op1f_more_get(&op1f_card_illusions, ASK_ENGINE, s, l ? M_ID2 : M_ID1, &id);
            op1f_more_get(&op1f_card_illusions, ASK_ENGINE, s, l ? M_KIND2 : M_KIND1, &kind);
            if (kind && id > 0 && (u32)id == n) m |= 1u << s;
        }
    }
    return m;
}
static void files_erase_unused(u32 riding) {
    u32 done = 0;
    for (u32 i = 0; i < temps_n && done < (u32)ERASE_A_FRAME; ) {
        const u32 n = temps[i];
        if (slot_uses(riding, n)) { ++i; continue; }
        if (job.kind == JOB_LOAD && job.file && job.id == n) { ++i; continue; }
        char name[16]; ill_name(name, n);
        const int r = op1f_remove(&op1f_card_illusions, FOLDER_TEMP, name);
        if (r == 0 || r == OP1F_NO_FILE) {
            temps_drop(n); if (r == 0 && fl_count[FOLDER_TEMP]) fl_count[FOLDER_TEMP] = fl_count[FOLDER_TEMP] - 1u;
            op1f_log(3, LOG_FILE, __LINE__, "illusions: illusionstemp/%s erased: no sound uses it (%s), frame %u", name, r == 0 ? "removed" : "already gone", frame_count);
            ++done; continue;                             // temps[i] now holds another number
        }
        op1f_log(2, LOG_FILE, __LINE__, "illusions: illusionstemp/%s not erased (%d)", name, r);
        ++i; ++done;
    }
    if (done >= (u32)ERASE_A_FRAME) fl_erase = 1;          // more next frame
}
// A save of slot s: its temporary files written into a layer folder (from the region, which is the file), then removed
// from illusionstemp. 1 when done, 0 to try again (a layer still loading).
static int files_save(u32 s) {
    for (u32 l = 0; l < (u32)LAYERS; ++l) {
        int id = 0, kind = 0;
        op1f_more_get(&op1f_card_illusions, ASK_ENGINE, s, l ? M_ID2 : M_ID1, &id);
        op1f_more_get(&op1f_card_illusions, ASK_ENGINE, s, l ? M_KIND2 : M_KIND1, &kind);
        if (!kind || id <= 0 || !temps_has((u32)id)) continue;
        const u32 at = s * 2u + l, n = (u32)id;
        if (!(have[at].valid && have[at].file && have[at].id == n && lay_frames[at])) return 0;   // not in its region yet
        const u32 f = layer_folder(), frames = lay_frames[at];
        if (fl_count[f] >= (u32)SHOWN_MOST) op1f_log(2, LOG_FILE, __LINE__, "illusions: illusions and illusions_2 both hold 64 files or more: %s goes into illusions_2 past the 64 the disk mode shows (see illusions_2/READ_ME_file_count.txt)", "the file");
        char name[16]; ill_name(name, n);
        const int w = op1f_write(&op1f_card_illusions, f, name, region(s, l), wav_bytes(frames));
        if (w != (int)wav_bytes(frames)) { op1f_log(2, LOG_FILE, __LINE__, "illusions: synth %u layer %u: %s not written into folder %u (%d): kept temporary", s + 1u, l + 1u, name, f + 1u, w); continue; }
        fl_count[f] = fl_count[f] + 1u; fl_note_dirty = 1;
        const int r = op1f_remove(&op1f_card_illusions, FOLDER_TEMP, name);
        if (r == 0 && fl_count[FOLDER_TEMP]) fl_count[FOLDER_TEMP] = fl_count[FOLDER_TEMP] - 1u;
        temps_drop(n);
        op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u layer %u: %s kept: moved into folder %u (%u bytes; removed from illusionstemp: %d), frame %u",
                 s + 1u, l + 1u, name, f + 1u, wav_bytes(frames), r, frame_count);
    }
    return 1;
}
// The sound loaded on slot s stays: each layer copied as a new temporary file, the slot pointed at it. 1 when done.
static int files_copy(u32 s) {
    int code = 0;
    if (op1f_param_get(&op1f_card_illusions, ASK_ENGINE, s, P_PRESET, &code) == 0 && code >= (int)PRESET_CODE_LOW) return 0;   // a factory preset still being given
    Have w[LAYERS];
    for (u32 l = 0; l < (u32)LAYERS; ++l) {
        if (!want_of(s, l, &w[l])) return 0;
        const u32 at = s * 2u + l;
        if (w[l].kind != HAVE_NONE && !same(&have[at], &w[l])) return 0;   // still loading
    }
    for (u32 l = 0; l < (u32)LAYERS; ++l) {
        const u32 at = s * 2u + l;
        if (w[l].kind == HAVE_NONE) continue;
        char from[40];                                     // v0.41: a factory layer is named as one, not as an old .ilm
        if (w[l].file) ill_name(from, w[l].id);
        else if (w[l].id >= (u32)IL_PRESET_ID_LOW) { static const char F[] = "factory layer xxxx (in the pack)"; u32 i = 0; for (; F[i]; ++i) from[i] = F[i]; from[i] = 0; hex4(from + 14, w[l].id); }
        else file_name(from, w[l].id);
        if (!lay_frames[at]) { op1f_log(2, LOG_FILE, __LINE__, "illusions: synth %u layer %u: %s could not be loaded: not copied", s + 1u, l + 1u, from); continue; }
        const u32 n = ill_next(), frames = lay_frames[at];
        if (!n) { op1f_log(2, LOG_FILE, __LINE__, "illusions: no free file number: synth %u layer %u not copied", s + 1u, l + 1u); continue; }
        char name[16]; ill_name(name, n);
        const int wr = op1f_write(&op1f_card_illusions, FOLDER_TEMP, name, region(s, l), wav_bytes(frames));
        if (wr != (int)wav_bytes(frames)) { op1f_log(2, LOG_FILE, __LINE__, "illusions: synth %u layer %u: copy %s not written (%d): the sound keeps %s", s + 1u, l + 1u, name, wr, from); continue; }
        fl_count[FOLDER_TEMP] = fl_count[FOLDER_TEMP] + 1u; temps_add(n);
        op1f_more_set(&op1f_card_illusions, ASK_ENGINE, s, l ? (u32)M_ID2 : (u32)M_ID1, (int)n);
        op1f_more_set(&op1f_card_illusions, ASK_ENGINE, s, l ? (u32)M_KIND2 : (u32)M_KIND1, 1);
        have[at].id = n; have[at].file = 1;              // the region already holds it: no reload
        op1f_log(3, LOG_FILE, __LINE__, "illusions: synth %u layer %u: %s copied as illusionstemp/%s (%u bytes, temporary until the sound is saved), frame %u",
                 s + 1u, l + 1u, from, name, wav_bytes(frames), frame_count);
    }
    return 1;
}
// illusionstemp/temp_list.txt: each temporary file and the synth slots using it (for the owner to read on the computer).
static void files_write_list(u32 riding) {
    static char text[TEMPS_MOST * 40 + 192];
    u32 k = 0;
    static const char HEADER[] = "temporary layer files of illusions: a save of a sound keeps them\n";
    for (u32 i = 0; HEADER[i]; ++i) text[k++] = HEADER[i];
    for (u32 i = 0; i < temps_n; ++i) {
        char name[16]; ill_name(name, temps[i]);
        for (u32 j = 0; name[j]; ++j) text[k++] = name[j];
        const u32 m = slot_uses(riding, temps[i]);
        static const char USED[] = " used by synth", NONE[] = " used by no sound (erased at the next load or save)";
        if (m) { for (u32 j = 0; USED[j]; ++j) text[k++] = USED[j]; for (u32 sl = 0; sl < (u32)SLOTS; ++sl) if ((m >> sl) & 1u) { text[k++] = ' '; text[k++] = (char)('1' + sl); } }
        else for (u32 j = 0; NONE[j]; ++j) text[k++] = NONE[j];
        text[k++] = '\n';
    }
    for (u32 j = 0; LAST_TAG[j]; ++j) text[k++] = LAST_TAG[j];   // v0.41: the last number given (never given again)
    { char t[16]; ill_name(t, ill_max); for (u32 j = 4; j < 9u; ++j) text[k++] = t[j]; }
    static const char LAST_END[] = " (numbers are never given twice)\n";
    for (u32 j = 0; LAST_END[j]; ++j) text[k++] = LAST_END[j];
    const int w = op1f_write(&op1f_card_illusions, FOLDER_TEMP, LIST_NAME, text, k);
    if (w != (int)k) op1f_log(2, LOG_FILE, __LINE__, "illusions: illusionstemp/temp_list.txt not written (%d)", w);
    fl_list_dirty = 0;
}
// v0.41 (Krikor): illusions_2/READ_ME_file_count.txt: each layer folder's real count, and how to see the files the disk
// mode does not show (it shows the first 64 files of a folder).
static void put_text(char* t, u32* k, const char* s) { while (*s) t[(*k)++] = *s++; }
static void put_dec(char* t, u32* k, u32 v) {              // no division on the unit
    static const u32 P10[5] = {10000u, 1000u, 100u, 10u, 1u};
    u32 started = 0;
    for (u32 i = 0; i < 5u; ++i) { u32 d = 0; while (v >= P10[i]) { v -= P10[i]; ++d; } if (d || started || i == 4u) { t[(*k)++] = (char)('0' + d); started = 1; } }
}
static void files_write_note(void) {
    static char text[2048];
    u32 k = 0;
    if (!fl_note) fl_count[FOLDER_NOTE] = fl_count[FOLDER_NOTE] + 1u;   // the note itself is one of illusions_2's files
    const u32 c0 = fl_count[0], c1 = fl_count[1], h0 = c0 > (u32)SHOWN_MOST ? c0 - (u32)SHOWN_MOST : 0u, h1 = c1 > (u32)SHOWN_MOST ? c1 - (u32)SHOWN_MOST : 0u;
    put_text(text, &k, "illusions: its layer files on this unit (this note is written again by illusions at each start, after each disk mode and after each save of a sound)\n\n");
    put_text(text, &k, "The computer (disk mode) shows only the first 64 files of each folder.\n");
    put_text(text, &k, "illusions   : "); put_dec(text, &k, c0); put_text(text, &k, " file(s) on the unit, "); put_dec(text, &k, h0); put_text(text, &k, " of them not shown on the computer\n");
    put_text(text, &k, "illusions_2 : "); put_dec(text, &k, c1); put_text(text, &k, " file(s) on the unit (this note included), "); put_dec(text, &k, h1); put_text(text, &k, " of them not shown on the computer\n");
    put_text(text, &k, "Not shown on the computer in all: "); put_dec(text, &k, h0 + h1); put_text(text, &k, "\n\n");
    put_text(text, &k, "A saved sound's layer files go into the first of these two folders that shows fewer than 64 files. When both show 64, they go into illusions_2 past 64: kept and played by the sounds, but not shown on the computer.\n");
    put_text(text, &k, "The temporary files (drops and loaded sounds not saved yet) are in illusionstemp, listed in its temp_list.txt.\n\n");
    put_text(text, &k, "To see the files not shown: in disk mode, copy all the files of the folder to the computer (back up), remove them from the unit, then unmount and mount again (leave disk mode and enter it again: the unit makes its list of files when disk mode opens): the other files appear.\n");
    put_text(text, &k, "A layer file removed from the unit is no longer played by the sounds that use it, until it is copied back.\n");
    const int w = op1f_write(&op1f_card_illusions, FOLDER_NOTE, NOTE_NAME, text, k);
    if (w != (int)k) { op1f_log(2, LOG_FILE, __LINE__, "illusions: illusions_2/%s not written (%d)", NOTE_NAME, w); if (!fl_note) fl_count[FOLDER_NOTE] = fl_count[FOLDER_NOTE] - 1u; }
    else { fl_note = 1; op1f_log(3, LOG_FILE, __LINE__, "illusions: illusions_2/%s written: illusions %u file(s), illusions_2 %u, %u not shown on the computer", NOTE_NAME, c0, fl_count[1], h0 + h1); }
    fl_note_dirty = 0;
}
static void files_frame(const Op1fFrame* now) {
    if (!fl_scanned) { files_scan(); gd_begin(); fl_erase = 1; if (!fl_ready_at) fl_ready_at = frame_count; }
    else if (gd_step()) return;                            // v0.53: the presets' names, one a frame, before anything else
    if (!fl_hello) { fl_hello = 1; op1f_log(3, LOG_FILE, __LINE__, "illusions: " IL_BUILD ": layer files as ill_ WAV, temporary in illusionstemp until saved, kept in illusions / illusions_2"); }
    const u32 riding = op1f_riding(&op1f_card_illusions, ASK_ENGINE);
    if (!fl_start_seen && frame_count - fl_ready_at < (u32)FILES_SETTLE * 5u) return;   // the slots' sounds back from the start first
    if (job.kind != JOB_NONE || drop_ticket) return;      // a load or a drop under way: its region is not settled
    for (u32 s = 0; s < (u32)SLOTS; ++s) {                 // saves first (their files leave illusionstemp)
        if (!((fl_save >> s) & 1u)) continue;
        if (!((riding >> s) & 1u)) { fl_save &= ~(1u << s); continue; }
        if (files_save(s)) fl_save &= ~(1u << s);
        else if (++fl_save_wait[s] > (u32)SAVE_GIVE_UP) { fl_save &= ~(1u << s); op1f_log(2, LOG_FILE, __LINE__, "illusions: synth %u: its save's files not moved (layers not in place): kept temporary", s + 1u); }
        else return;
    }
    if (now->screen != (u32)LIST_SCREEN) {                // copies only for a sound that stays (the list closed)
        for (u32 s = 0; s < (u32)SLOTS; ++s) {
            if (!((fl_copy >> s) & 1u)) continue;
            if (!((riding >> s) & 1u)) { fl_copy &= ~(1u << s); continue; }
            if (files_copy(s)) fl_copy &= ~(1u << s);
            return;                                        // one slot a frame
        }
    }
    if (fl_erase) { fl_erase = 0; files_erase_unused(riding); }
    if (fl_list_dirty && !fl_erase) files_write_list(riding);
    else if (fl_note_dirty && !fl_erase) files_write_note();   // v0.41: one small write a frame
}

// v0.42: each frame: off SAMPLING (or the page gone) with nothing recording, the source goes back to DROP (Krikor, round 4);
// the STEREO CUT the stage folds by (the shown sound's, until a recording starts); the meter (M1, Krikor round 3: approximate,
// mainly to see digital clipping): the stage's largest |sample| since the last frame in dB of the unit's full scale, held and
// falling 1 dB a frame; the page adds DRIVE to it, its 0 the analog stages' clip point (LINE's 0, v0.33e).
static const unsigned short DB_AT[61] = {
    32767, 29205, 26029, 23198, 20675, 18427, 16423, 14637, 13045, 11627, 10362, 9235, 8231, 7336, 6538, 5827, 5193, 4629, 4125, 3677,
    3277, 2920, 2603, 2320, 2068, 1843, 1642, 1464, 1305, 1163, 1036, 924, 823, 734, 654, 583, 519, 463, 413, 368,
    328, 292, 260, 232, 207, 184, 164, 146, 130, 116, 104, 92, 82, 73, 65, 58, 52, 46, 41, 37, 33};   // 32768 x 10^(-d / 20), d 0..60 (d 0: 32767, the full scale)
static int db_of(u32 p) { int d = 0; while (d < 60 && p < DB_AT[d]) ++d; return -d; }
static void rec_frame(u32 where) {
    if (rec_state == (u32)REC_IDLE) {
        if (loop_view != VIEW_SAMPLING || where >= (u32)SLOTS) { if (rec_source != (u32)REC_DROP) rec_source = REC_DROP; }
        else { int f = FOLD_MIX; op1f_more_get(&op1f_card_illusions, ASK_ENGINE, where, M_FOLD, &f); rec_fold = (u32)il_clamp(f, FOLD_MIX, FOLD_R); }
    }
    if (rec_source != (u32)REC_DROP) {
        const u32 p = rec_peak; rec_peak = 0;
        if (rec_state != (u32)REC_IDLE && job.kind == JOB_REC && p > rec_loud) rec_loud = p;   // v0.45 (Krikor): for the log
        const int d = db_of(p);
        meter_db = d >= meter_db ? d : meter_db - 1 < -60 ? -60 : meter_db - 1;
    } else meter_db = -60;
}

extern "C" void illusions_frame(const Op1fFrame* now) OP1F_NAMED("illusions_frame");
extern "C" void illusions_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    ++frame_count;
    files_told(now);                                       // v0.40: the base's keeps reports (loads, saves, engines, the start)
    if (!page.stood) {
        if (op1f_page_stand_in(&op1f_card_illusions, ASK_ENGINE, 0)) page.stood = 1;
        else if (!page.refusal_said) { page.refusal_said = 1; op1f_log(2, LOG_FILE, __LINE__, "illusions: the base did not take its page"); }
    }
    if (!pool) {
        u8* m = (u8*)op1f_memory(&op1f_card_illusions, ASK_MEMORY);
        if (m) { pool = m; rec_ring = (short*)(m + (u32)(SLOTS * LAYERS) * (u32)REGION); page_kept = (unsigned short*)(m + (u32)(SLOTS * LAYERS) * (u32)REGION + (u32)RING_BYTES);   // v0.42: the ring past the layers
                 op1f_log(3, LOG_FILE, __LINE__, "illusions: %u layers of %u bytes ready, the recording ring of %u bytes (marks %u %u %u)", (u32)(SLOTS * LAYERS), (u32)REGION, (u32)RING_BYTES, op1f_sample_1, op1f_more_1, op1f_read_part_1); }
        else if (frame_count > 600u && !said_memory) { said_memory = 1; op1f_log(2, LOG_FILE, __LINE__, "illusions: no working memory for the layers yet"); }
    }
    const u32 where = shown_where;
    watch_drop_keys();
    rec_frame(where);                                      // v0.42: the source back to DROP off SAMPLING, STEREO CUT, the meter
    if (!now->disk) apply_presets(op1f_riding(&op1f_card_illusions, ASK_ENGINE));   // v0.20: before the layers' loads
    if (pool && !now->disk) {
        watch_drop();
        watch_rec();                                       // v0.42
        step_job();
        importing = job.kind == JOB_FEED ? 1u : 0u;
        look_for_work(op1f_riding(&op1f_card_illusions, ASK_ENGINE));
        files_frame(now);                                  // v0.40: copies, saves, erases of the layer files
    } else if (now->disk && !said_files) { said_files = 1; say("disk mode: layers wait"); }
    if (now->disk == 0 && said_files) { said_files = 0; fl_scanned = 0; if (job.kind == JOB_NONE) say(""); }   // v0.40: the folders read again after disk mode
    if (where < (u32)SLOTS) {                                // v0.33: MAIN's shift knobs, the area shown, the erase (any page)
        apply_main_shift(where);
        if (loop_view) apply_views(where); else ui_seen_view = VIEW_NONE;
        apply_erase(where);
    }
    if (frame_count - said_turns_at >= 600u) {               // v0.5: every ~10 s with turns: the main view's ochre / grey / red
        said_turns_at = frame_count;                         // turns seen, and with shift
        const u32 t = turns_seen, ts = turns_shift_seen;
        if (t != said_turns && said_shift < 200u) {
            op1f_log(3, LOG_FILE, __LINE__, "illusions: main view turns of ochre / grey / red: %u, %u with shift (since the start %u, %u)", t - said_turns, ts - said_turns_shift, t, ts);
            said_turns = t; said_turns_shift = ts; said_shift = said_shift + 1u;
        }
    }
    if (frame_count - vel_said_at >= 600u) {                 // v0.23: every ~10 s with notes: the lowest / highest velocity
        vel_said_at = frame_count;
        const u32 n = vel_notes;
        if (n != vel_said_notes) {
            op1f_log(3, LOG_FILE, __LINE__, "illusions: velocity lowest %u highest %u (%u notes)", vel_lo, vel_hi, n - vel_said_notes);
            vel_said_notes = n; vel_reset = 1;
        }
    }
    const u32 how = shown_how;
    if (now->page == &op1f_card_illusions && now->canvas != 0 && (how & (u32)OP1F_SHOWN_UP) && where < (u32)SLOTS) skin_frame(now, where, how);
    if (frame_count - skin_said >= 600u && skin_full + skin_held + skin_back) {   // v0.14: every ~10 s with the page up: frames drawn whole / held
        op1f_log(3, LOG_FILE, __LINE__, "illusions: page %u frames drawn whole, %u held (hold mark %u), %u put back from the kept page", skin_full, skin_held, op1f_hold_1, skin_back);
        skin_full = skin_held = skin_back = 0; skin_said = frame_count;
    }
}
