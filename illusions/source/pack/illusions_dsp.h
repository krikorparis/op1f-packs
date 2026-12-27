// illusions_dsp.h: the sound of the illusions engine (an Ensoniq Mirage voice, from Illusions), in fixed point for the
// OP-1 Field: 32-bit integers only, no float, no 64-bit type, no division by the compiler, no library call.
// v0.3: the filter's table reads from the tables' centres and its stages' rounding once a block: the same output to
// the bit (computer test: 72 cases, 12.9 M samples), 2 % (mono) to 8 % (stereo) fewer Blackfin instructions.
// v0.4: each layer's VOLUME (-inf, -48..+24 dB, before the voice line, a soft knee from 1.5 to 2.5 of full scale past
// 0 dB), TUNE (-1200..+1200 cents) and PLAY MODE (FWD, BWD, PP FWD, PP BWD, TRIG). At 0 dB, 0 cents and FWD the output
// is v0.3's to the bit.
// v0.6: no change to the sound: the fade's test taken out of the sample loop when no fade runs (FADE), and a voice put
// to rest once both oscillators have stopped (or have nothing to play) and it has rung out under -78 dB.
// v0.7 (Krikor's 8 and 9 of CPU_OPTIONS.md): the voice filter's stages truncate instead of rounding (69-112 dB under the
// signal), and the resonance feedback is skipped at RESO 0 (no change). The import's sampling filter keeps its rounding.
// v0.8: no change to the sound (the same output to the bit): a mono block without a fade runs in two passes, the DOC and
// the voice line a DOC frame (3 samples) a turn, then the filter, the coupling and the output a sample a turn; on the
// unit both by hand in Blackfin assembly (illusions_filt_bfin.h, written by opt/asm/gen_filt.py), the C here being
// their reference (and what the computer tests run). Proved in the GNU Blackfin simulator against v0.7.
// v0.10 (Krikor): each layer's loop crossfade (IlLayer.fade, % of the loop; il_xf_of, il_xfade), FWD and BWD, in the C and
// the assembly. At 0 % the output is v0.8's (and v0.7's) to the bit.
// v0.13 (Krikor): oscillator 2 as the Mirage's, from Illusions (the plugin's OS 3.2 code and its DOC / voice line):
// - OSC2 DETUNE 0..99 is [33]: added to oscillator 2's DOC frequency word (word 512 = one frame a DOC frame), so
//   + 128 x detune to the 16.16 step a DOC frame: a fixed offset in Hz, not cents (beating at about the same rate over
//   the keyboard); halved for notes under 52 (the Mirage's lowest 16 keys) unless it is 1 (OS $8D33-$8D3E, $8C73).
// - oscillator 2 starts 4 or 5 DOC frames after oscillator 1 (the OS sets up pair 1, then pair 2: 300 CPU cycles at
//   2 MHz = 4.41 frames, so 5 frames for 41 % of the notes; measured on Illusions' machine: 4 or 5): the static comb
//   (phasing) heard with no detune. It is silent (the centre line) until then.
// - on the voice line oscillator 2 is strobed 2 us after oscillator 1 (DOC slots 4v and 4v + 2; was half a frame).
// LAYER MIX is unchanged (0 oscillator 1 alone, 50 both full, 100 oscillator 2 alone: the Mirage's shape), without
// the Mirage's +7 floor on both levels (Krikor). The asm is unchanged but for the node's constants (gen_filt.py).
// Used by illusions.cpp (the pack) and by the computer tests (test_render.cpp, test_import.cpp).
//
// One voice (render, the audio thread): two DOC oscillators reading 8-bit wavesamples without interpolation at 29,400 Hz
// (one DOC frame = 3 output samples at 88,200 Hz), each with its own loop; the voice line's RC node (osc A at tick 0,
// osc B at tick 34 of the frame's 68, three bins a frame); the CEM3328 low-pass as filter G (an input tanh table and
// every stage saturating through a correction table, resonance with full compensation, the Mirage's cutoff, resonance
// range and key tracking); the coupling capacitor C182 into 15k (3.2 Hz). Stereo wavesamples run a second line, filter
// and coupling for the right.
//
// The import (the frame function, a chunk a frame): the Mirage's sampling path, see "the import" below.
//
// Q formats: oscillator values Q14 (8-bit code - 128, x 128); the node and the bins Q14; filter states Q26 (1.0 = 2^26),
// stages clamped at +-2; coefficient g = gm 2^-ge (gm Q11); k = km 2^(5 - ksh) / 2048 (km Q11); the input scale in11
// = 0.5 (1 + k) Q11 (0.5: the calibrated DOC level of the tests); output Q31.
#pragma once
#include "illusions_tables.h"
#include "illusions_filt_tab.h"                         // v0.50: the filter's tables as its assembly reads them

typedef unsigned int il_u32;
#include "illusions_voices.h"                            // v0.55: what makes each voice its own

// ---------------------------------------------------------------- small helpers
static inline int il_clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
// a copy of whole words (no struct assignment: a compiler may make that a call to memcpy, which the pack does not link)
static inline void il_copy(void* to, const void* from, unsigned bytes) {
    int* t = (int*)to; const int* f = (const int*)from;
    for (unsigned i = 0; i < bytes / 4u; ++i) t[i] = f[i];
}
// (a x b) >> 32 for two unsigned words, from 16-bit halves (no 64-bit type); exact but for the lowest bit's carry
static inline il_u32 il_mulhi(il_u32 a, il_u32 b) {
    const il_u32 ah = a >> 16, al = a & 0xffffu, bh = b >> 16, bl = b & 0xffffu;
    const il_u32 mid1 = ah * bl, mid2 = al * bh, lo = al * bl;
    const il_u32 carry = ((mid1 & 0xffffu) + (mid2 & 0xffffu) + (lo >> 16)) >> 16;
    return ah * bh + (mid1 >> 16) + (mid2 >> 16) + carry;
}
// v0.24: x x 2^n for a signed x (x << n on a negative x is undefined in C++ before C++20; -fsanitize=shift flagged 22
// places). Written as a multiply, the Blackfin compiler makes the same code as the shift did (the whole render and import
// to the instruction); the values never leave 32 bits (-fsanitize=signed-integer-overflow over every test).
static inline int il_shl(int x, int n) { return x * (1 << n); }
// a / b, restoring, written out (no library division on the unit). The frame thread's; render only when a loop's
// crossfade changes length (v0.10), once.
#if defined(__bfin__) && defined(IL_ASM)
extern "C" il_u32 il_udiv_m(il_u32 a, il_u32 b);             // v0.50: by hand (illusions_filt_bfin.h): only the quotient's own bits
#define il_udiv(a, b) il_udiv_m(a, b)
#define IL_UDIV_C il_udiv_c
#else
#define IL_UDIV_C il_udiv
#endif
static inline il_u32 IL_UDIV_C(il_u32 a, il_u32 b) {
    il_u32 r = 0, q = 0;
    for (int bit = 31; bit >= 0; --bit) { r = (r << 1) | ((a >> bit) & 1u); if (r >= b) { r -= b; q |= 1u << bit; } }
    return q;
}
// tanh of a Q22 argument (held to +-4), Q22, from IL_TANH with 15 bits of fraction
static inline int il_tanh22(int x) {
    const int lim = (4 << 22) - 1; x = x > lim ? lim : (x < -lim ? -lim : x);
    const short* t = IL_TANH + 512 + (x >> 15);              // v0.3: from the table's centre ((x + 2^24) >> 15 = (x >> 15) + 512)
    const int fr = x & 0x7fff, a = t[0];
    return il_shl(a, 8) + (((t[1] - a) * fr) >> 7);
}
// a stage's step: (d (Q26) x gm (Q11)) >> (3 + ge), d taken in Q18, rounded
static inline int il_step(int d26, int gm, int sh, int rnd) { return ((d26 >> 8) * gm + rnd) >> sh; }   // rnd = 1 << (sh - 1)
// v0.7: the voice filter's step, truncated (no rounding term): 5 % fewer instructions, 69-112 dB under the signal
static inline int il_step_t(int d26, int gm, int sh) { return ((d26 >> 8) * gm) >> sh; }
// a stage's saturation: the state held to +-2, then t = s + corr[round(s)] (Q26)
#define IL_LT ((2 << 26) - (1 << 15))
#define IL_LT4 ((4 << 26) - (1 << 16))
static inline int il_sat(int* s) {
    int v = *s;
    // v0.3: (v + 2^27 + 2^15) >> 16 = (((v >> 15) + 1) >> 1) + 2048, the index from the table's centre; within +-2048
    // exactly while |v| <= IL_LT (the state's clamp), so the rare clamp is tested on the index
    int i = ((v >> 15) + 1) >> 1;
    if (__builtin_expect((il_u32)(i + 2048) > 4096u, 0)) { v = v > 0 ? IL_LT : -IL_LT; *s = v; i = v > 0 ? 2048 : -2048; }   // rare
    return v + il_shl(IL_CORR[2048 + i], 12);
}

// the same over +-4 (the import's sampling filter: a driven input takes its stages past 2), the table's step 1/512
static inline int il_sat4(int* s) {
    int v = *s;
    if ((il_u32)(v + IL_LT4) > 2u * (il_u32)IL_LT4) { v = v > 0 ? IL_LT4 : -IL_LT4; *s = v; }
    return v + il_shl(IL_CORR4[(v + (4 << 26) + (1 << 16)) >> 17], 13);
}

// ---------------------------------------------------------------- the filter (CEM3328, filter G)
struct IlCem { int s[4], t[4]; };
struct IlCoef { int gm, sh, in11, km, ksh, rnd; };          // rnd: the stages' rounding, 1 << (sh - 1)
// The Mirage's controls to the filter's coefficients: code 0..255 (cutoff x 2 + key tracking), res 0..40.
static inline void il_coef(IlCoef* c, int code, int res) {
    code = il_clamp(code, 0, 255); res = il_clamp(res, 0, 40);
#ifndef IL_SAME_VOICES
    // v0.55 (Krikor): the voice's own cutoff (between two codes of the tables, a straight line) and resonance, as the Illusions plugin's voices
    const int at = il_clamp((code << 8) + IL_VCUT[il_vno].a + ((IL_VCUT[il_vno].b * code) >> 8), 0, 255 << 8), f = at & 255;
    code = at >> 8;
    const int next = code < 255 ? code + 1 : 255, g0 = IL_GM[code], g1 = IL_GM[next] << (IL_GE[code] - IL_GE[next]);
    c->gm = g0 + (((g1 - g0) * f) >> 8); c->sh = 3 + IL_GE[code]; c->rnd = 1 << (c->sh - 1);
    const int k12 = ((int)IL_VKBASE[il_vno][res] * (IL_KCORR[code] + (((IL_KCORR[next] - IL_KCORR[code]) * f) >> 8))) >> 12;   // k, Q12 (0..15.8)
#else
    c->gm = IL_GM[code]; c->sh = 3 + IL_GE[code]; c->rnd = 1 << (c->sh - 1);
    const int k12 = (IL_KBASE[res] * IL_KCORR[code]) >> 12;                 // k, Q12 (0..15.7)
#endif
    c->in11 = 1024 + (k12 >> 2);                                             // 0.5 (1 + k), Q11: full compensation
    if (k12 <= 0) { c->km = 0; c->ksh = 0; return; }
    int ke = 0, km = k12;                                                    // k = km 2^ke / 2048, km 1024..2047
    while (km >= 4096) { km >>= 1; ++ke; }                                   // km / 4096 = k / 2^ke, brought into 0.5..1
    while (km < 2048) { km <<= 1; --ke; }
    c->km = km >> 1; c->ksh = 5 - ke;                                        // Q12 -> Q11 mantissa
}
static inline int il_cem(IlCem* f, const IlCoef* c, int x14) {
    const int xi = (il_clamp(x14, -65535, 65535) * c->in11) >> 3;           // Q14 x Q11 = Q25 -> Q22
    const int fb = c->km ? ((f->s[3] >> 10) * c->km) >> c->ksh : 0;          // Q16 x Q11 -> Q22; v0.7: none at RESO 0
    const int u = il_shl(il_tanh22(xi - fb), 4), sh = c->sh, gm = c->gm;
    f->s[0] += il_step_t(u - f->t[0], gm, sh);       f->t[0] = il_sat(&f->s[0]);
    f->s[1] += il_step_t(f->t[0] - f->t[1], gm, sh); f->t[1] = il_sat(&f->s[1]);
    f->s[2] += il_step_t(f->t[1] - f->t[2], gm, sh); f->t[2] = il_sat(&f->s[2]);
    f->s[3] += il_step_t(f->t[2] - f->t[3], gm, sh); f->t[3] = il_sat(&f->s[3]);
    return f->s[3];
}

// ---------------------------------------------------------------- a layer, as render reads it
// data: 8-bit codes (left, right in turn when stereo); frames: its length; st: its sample time (pitch); loop_* in
// frames (end exclusive), loop_end > loop_start when the loop is on; play_*: where a note starts and, without a loop,
// stops (end exclusive; play_end 0: the layer's end).
// mode (v0.4): IL_FWD, IL_BWD (from the end backwards), IL_PPF / IL_PPB (ping-pong inside the loop, or inside start..end
// without one, starting forwards / backwards), IL_TRIG (forwards, no loop: the caller clears it).
enum { IL_FWD = 0, IL_BWD = 1, IL_PPF = 2, IL_PPB = 3, IL_TRIG = 4, IL_MODES = 5 };
struct IlLayer {
    const unsigned char* data; il_u32 frames, stereo, st, loop_start, loop_end, play_start, play_end, mode;
    il_u32 fade;                            // v0.10: the loop's crossfade, 0..100 % of the loop (the caller's); 0 off
    il_u32 xb, xn, xq, xbk;                 // v0.10, il_render's: the crossfade's zone [xb, xb + xn), 2^23 / xn, backwards
    il_u32 nq;                              // v0.19: the layer's gain to full scale as a modulator, 32768 / its peak (1..128
                                            // codes from 128), at most 32767 (the caller's, worked out when the layer is loaded)
    il_u32 pn[2], pq[2];                    // v0.25, il_render's: fwdbwd's turn crossfade at the loop start (0) and end (1):
                                            // its length in frames each side of the turn, and 2^24 / it (il_pp_of)
};

// One voice's memory (as the base hands it, zeroed at first).
struct IlVoice {
    il_u32 idx[2], frac[2], on[2];          // each oscillator: frame, 16-bit fraction, sounding
    int node[2], bin[2][3], bi;             // the line for left and right, its three bins, the bin to read
    IlCem cem[2];
    int ac[2];                              // coupling capacitor: low-pass of the output, Q29
    il_u32 sounding;                        // a note began since the voice was handed over
    int gain, gain_to;                      // output fade, Q15 (for a drop: down to 0)
    int dir[2];                             // v0.4: each oscillator's way, ping-pong (-1 backwards; 0 or 1 forwards)
    il_u32 spare[6];                        // 0..3: the crossfades (v0.10); 4: v0.13, samples before oscillator 2 starts;
                                            // 5: v0.13, the start offset's pseudo-random state
    il_u32 pan[6];                          // v0.17: AUTO PAN: 0 the place (0..7), 1 the key of the gains below, 2/3 left /
                                            // right gain Q8 (OUTPUT included), 4/5 their limits (illusions.cpp)
    il_u32 keys[5];                         // v0.21 KEYS (illusions.cpp, il_keys_of): 0 the note latched at its start + 1
                                            // (0: none yet), 1 the key of the values below, 2/3 layer 1 / 2 weight
                                            // (Q15, 32768 = full), 4 the modulation's scale (Q15, 32768 = full)
    il_u32 kh[3];                           // v0.22 (illusions.cpp): 0 the number of the heard note the voice took (0: none),
                                            // 1 blocks left to look again once the step stands still, 2 the last block's step
    il_u32 vel[5];                          // v0.23 VEL (illusions.cpp; v0.24 the return at key-up): 0 the velocity + 1 (0: no
                                            // note begun), bit 8: the key let go; 1 vel mix's layer 2 share + 1 (Q16; 0: vel mix
                                            // off at the note's start); 2 the OSC2 DETUNE offset (low 16 bits, signed) and the
                                            // modulation's (high 16, signed) from vel det / vel mod; 3 the return's place since
                                            // key-up, vel mix (low 16) and vel det (high 16); 4 vel mod's (low 16): 0..65535 (done)
    il_u32 low;                             // v0.51: blocks in a row under low_lim with both oscillators stopped (il_render's rest)
};
static_assert(sizeof(IlVoice) <= 256, "the recipe's voice_bytes");

// The controls of one block (from the knob values and the more values; filled by the caller).
struct IlBlock {
    il_u32 step;                            // the unit's step (2^32 a cycle at 88,200 Hz)
    int freq, res, track, mix, detune;      // 0..99, 0..40, 0..4, 0..100, 0..99 (v0.13: the Mirage's [33])
    IlLayer layer[2];                       // layer 2 already resolved (its own, or layer 1's)
    int vol[2], tune[2];                    // v0.4: each layer's VOLUME (0 -inf, 1..73 = -48..+24 dB, 49 = 0 dB) and TUNE (cents)
    int quiet;                              // fade out and stay silent
    int mod_amt, mod_type;                  // v0.18: oscillator 2 modulating oscillator 1: 0..100 (0 off), IL_MOD_...
    int kcut[2], kmcut, oct[2];             // v0.21 KEYS: what each layer's weight and the modulation's scale lose (Q15:
                                            // 0 nothing, v0.20 to the bit, 32768 all), each layer's octave (v0.22: -4..+4); all 0:
                                            // no KEYS (a block zeroed as before v0.21 plays as v0.20)
    int note1;                              // v0.50: the step's note + 1 when the caller has it (0: looked for here)
    // v0.51: what does not change from block to block, kept by the caller (all 0: worked out here, each block)
    const IlLayer* ready;                   // both layers with their crossfades worked out (layer[] above not read)
    il_u32 gen;                             // their number: another one each time they are worked out again
    struct IlPre* pre;                      // the voice's steps, levels and filter coefficients, kept while nothing they come from moves
    int low_lim;                            // the rest under a steady murmur: the largest |out| it may have (0: off)
};
struct IlPre { il_u32 gen, step; int detune, freq, res, mix, kc0, kc1, o0, o1; il_u32 inc0o, inc1; int ga, gb; IlCoef c; };
enum { IL_LOW_BLOCKS = 345 };               // 0.5 s
// v0.18 (Krikor): oscillator 2 modulates oscillator 1, a DOC frame at a time: RING (osc 1 x osc 2, from osc 1 alone to the
// product), FM (osc 2 moves osc 1's step: up to +-1 x it), AM (the DOC's own sync/AM mode: osc 2's byte as osc 1's
// volume, osc 2 itself silent at 100), SYNC (osc 2's loop wrap or turn restarts osc 1; the amount raises osc 1 up to
// +24 semitones). For the block: set by il_render (the audio thread's render only, a voice at a time).
enum { IL_MOD_RING = 0, IL_MOD_FM = 1, IL_MOD_AM = 2, IL_MOD_SYNC = 3, IL_MODS = 4 };
struct IlMod { int on, type, amt; il_u32 start0; int dir0; int nq, kq; };   // amt Q15 (100 -> 32768); osc 1's start and way (SYNC)
// v0.19 (Krikor): oscillator 2 taken at its layer's full scale as the modulator (nq: b x nq >> 8, held to -16384..16256,
// the range of a code); FM's deviation from oscillator 2's own step, an index of up to 8 (kq = inc1 x amt x 8 / 2^27,
// at most 32767: inc0 + kq x b >> 2)
static IlMod il_mod;

static inline int il_note_of(il_u32 step) {                 // the MIDI note nearest the step, 0..127
    int lo = 0, hi = 127;                                     // IL_NOTE_EDGE[n - 1]: the lowest step of note n
    while (lo < hi) { const int mid = (lo + hi + 1) >> 1; if (step >= IL_NOTE_EDGE[mid - 1]) lo = mid; else hi = mid - 1; }
    return lo;
}

// v0.4: BWD and the ping-pongs: the position moved `adv` frames its way (signed: a backward step may pass 0 first).
static inline il_u32 il_move(IlVoice* v, int o, const IlLayer* L, il_u32 i, il_u32 adv) {
    const int loop = L->loop_end > L->loop_start;
    int p = (int)i;
    if (L->mode == IL_BWD) {
        p -= (int)adv;
        if (loop) { const int ls = (int)L->loop_start, span = (int)(L->loop_end - L->loop_start); while (p < ls) p += span; }
        else if (p < (int)L->play_start) { v->on[o] = 0; p = (int)L->play_start; }
        return (il_u32)p;
    }
    const il_u32 end = L->play_end && L->play_end < L->frames ? L->play_end : L->frames;
    const int lo = loop ? (int)L->loop_start : (int)L->play_start, hi = loop ? (int)L->loop_end - 1 : (int)end - 1;
    if (hi <= lo) return (il_u32)(lo > 0 ? lo : 0);           // a span of one frame: it stays there
    int d = v->dir[o] < 0 ? -1 : 1;
    p += d > 0 ? (int)adv : -(int)adv;
    for (;;) {                                                // turned back at the edge it runs into (a note may start outside)
        if (d > 0 && p > hi) { p = 2 * hi - p; d = -1; }
        else if (d < 0 && p < lo) { p = 2 * lo - p; d = 1; }
        else break;
    }
    v->dir[o] = d;
    return (il_u32)p;
}

// v0.10: the loop's crossfade (Krikor). FWD: over the last xn frames before the loop's end the frame is mixed toward the
// one a loop earlier (i - span: the frames before the loop's start), all of it at the end, so the jump back to the start
// joins; BWD: the same over the first xn frames of the loop, toward i + span (the frames after its end). The DOC still
// reads one frame a step, no interpolation: the mix is of two 8-bit codes, code = a + ((b - a) w >> 15), w from 0 to
// just under 1 (Q15) along the zone. Ping-pong turns at the edges and needs none.
static inline int il_xmix(int a, int b, il_u32 w) { return il_shl((a + (((b - a) * (int)w) >> 15)) - 128, 7); }
static inline void il_xfade(const IlLayer* L, il_u32 i, int* vl, int* vr) {
    il_u32 d = i - L->xb; if (L->xbk) d = L->xn - 1u - d;
    const il_u32 w = (d * L->xq) >> 8, span = L->loop_end - L->loop_start, j = L->xbk ? i + span : i - span;
    if (L->stereo) { *vl = il_xmix(L->data[2 * i], L->data[2 * j], w); *vr = il_xmix(L->data[2 * i + 1], L->data[2 * j + 1], w); }
    else *vl = *vr = il_xmix(L->data[i], L->data[j], w);
}
// The crossfade of a layer for render: its length, xn = loop x fade % (held to the frames there are before the loop's
// start for FWD, after its end for BWD, and to the loop), and 2^23 / xn, kept in the voice's spare words (2 a layer) so
// the division runs only when the length changes. None without a loop, at 0 %, or in ping-pong.
static inline il_u32 il_xf_len(const IlLayer* L) {           // the crossfade's length in frames (also the page's)
    if (L->loop_end <= L->loop_start || !L->fade || !L->frames || (L->mode != IL_FWD && L->mode != IL_BWD)) return 0;
    const il_u32 span = L->loop_end - L->loop_start;
    il_u32 n = il_mulhi(span * (L->fade > 100u ? 100u : L->fade), 42949673u);   // span x % / 100 (2^32 / 100)
    const il_u32 room = L->mode == IL_BWD ? (L->frames > L->loop_end ? L->frames - L->loop_end : 0u) : L->loop_start;
    if (n > room) n = room;
    if (n > span) n = span;
    return n;
}
static inline void il_pp_of(IlLayer* L);
static inline void il_xf_of(IlLayer* L, IlVoice* v, int l) {
    L->xb = L->xn = L->xq = L->xbk = 0; L->pn[0] = L->pn[1] = 0;   // v0.25: and fwdbwd's turn crossfade (pq read only with pn)
    if (L->mode == IL_PPF || L->mode == IL_PPB) { if (L->fade && L->loop_end > L->loop_start) il_pp_of(L); return; }
    const il_u32 n = il_xf_len(L), back = L->mode == IL_BWD;
    if (!n) return;
    if (v->spare[2 * l] != n) { v->spare[2 * l] = n; v->spare[2 * l + 1] = il_udiv(1u << 23, n); }
    L->xn = n; L->xq = v->spare[2 * l + 1]; L->xbk = back; L->xb = back ? L->loop_start : L->loop_end - n;
}
// v0.25 (Krikor, option C's A): fwdbwd's turn crossfade, with the same value (fade 1 / fade 2). At a turn the wave's value
// goes on but its slope flips (a corner: a click unless the turn is at a peak or a trough). Around each turn (the loop's
// first frame lo and last frame hi), over the n frames s = 0..n-1 from it, the frame read is mixed with its mirror across
// the turn (lo - s, hi + s: frames outside the loop), w = (n - s) / 2n of it: half at the turn, none n frames away. The
// sound near a turn is then the wave's even part around it: no corner, so no click from the slope. The same frames are
// read on the way in and on the way out. n = loop x fade % / 2 (100 %: the two turns' zones fill the loop), held for
// each turn to the frames there are outside the loop (before lo, after hi). None without a loop, at 0 %, or in FWD / BWD.
static inline il_u32 il_pp_len(const IlLayer* L, int end) {  // a turn's zone in frames (also the page's): 0 lo, 1 hi
    if (L->loop_end <= L->loop_start || !L->fade || !L->frames || (L->mode != IL_PPF && L->mode != IL_PPB)) return 0;
    const il_u32 span = L->loop_end - L->loop_start;
    il_u32 n = il_mulhi(span * (L->fade > 100u ? 100u : L->fade), 21474837u);   // span x % / 200 (2^32 / 200)
    const il_u32 room = end ? (L->frames > L->loop_end ? L->frames - L->loop_end : 0u) : L->loop_start;
    return n > room ? room : n;
}
static il_u32 il_ppc[4];                                      // the last two lengths and their 2^24 / n (every voice's: n alone sets it)
static inline il_u32 il_pp_q(il_u32 n) {
    if (il_ppc[0] == n) return il_ppc[1];
    if (il_ppc[2] == n) return il_ppc[3];
    il_ppc[2] = il_ppc[0]; il_ppc[3] = il_ppc[1]; il_ppc[0] = n; il_ppc[1] = il_udiv(1u << 24, n);
    return il_ppc[1];
}
static inline void il_pp_of(IlLayer* L) {                    // (il_xf_of's, for a fwdbwd layer with a loop and a fade)
    const il_u32 n0 = il_pp_len(L, 0), n1 = il_pp_len(L, 1);
    L->pn[0] = n0; L->pn[1] = n1;
    if (n0) L->pq[0] = il_pp_q(n0);
    if (n1) L->pq[1] = il_pp_q(n1);
}
// a frame near a turn: its mix with the mirror frame (il_osc, before the step; the asm does the same in il_line_x's ping-pong)
static inline void il_ppmix(const IlLayer* L, il_u32 i, int* vl, int* vr) {
    il_u32 s = i - L->loop_start, j, w;
    if (s < L->pn[0]) { j = L->loop_start - s; w = ((L->pn[0] - s) * L->pq[0]) >> 10; }
    else { s = L->loop_end - 1u - i; if (s >= L->pn[1]) return; j = L->loop_end - 1u + s; w = ((L->pn[1] - s) * L->pq[1]) >> 10; }
    if (L->stereo) { *vl = il_xmix(L->data[2 * i], L->data[2 * j], w); *vr = il_xmix(L->data[2 * i + 1], L->data[2 * j + 1], w); }
    else *vl = *vr = il_xmix(L->data[i], L->data[j], w);
}

// The DOC: one oscillator's frame value (Q14, left and right) and its step on, with its layer's loop. MODES 0: FWD or
// TRIG only (v0.3's code); 1: the layer's PLAY MODE looked at.
template <int MODES>
static inline void il_osc(IlVoice* v, int o, const IlLayer* L, il_u32 inc, int* vl, int* vr) {
    if (!v->on[o] || L->frames == 0) { *vl = *vr = 0; return; }
    il_u32 i = v->idx[o];
    if (i >= L->frames) { v->on[o] = 0; *vl = *vr = 0; return; }
    if (L->stereo) { *vl = il_shl((int)L->data[2 * i] - 128, 7); *vr = il_shl((int)L->data[2 * i + 1] - 128, 7); }
    else { *vl = *vr = il_shl((int)L->data[i] - 128, 7); }
    if (L->xn && (il_u32)(i - L->xb) < L->xn) il_xfade(L, i, vl, vr);   // v0.10: in the loop's crossfade
    if (MODES && (L->pn[0] | L->pn[1])) il_ppmix(L, i, vl, vr);         // v0.25: near a fwdbwd turn
    const il_u32 f = v->frac[o] + inc;
    if (MODES && L->mode != IL_FWD && L->mode != IL_TRIG) { v->frac[o] = f & 0xffffu; v->idx[o] = il_move(v, o, L, i, f >> 16); return; }
    i += f >> 16; v->frac[o] = f & 0xffffu;
    if (L->loop_end > L->loop_start) {
        const il_u32 span = L->loop_end - L->loop_start;
        while (i >= L->loop_end) i -= span;
    } else if (i >= (L->play_end && L->play_end < L->frames ? L->play_end : L->frames)) v->on[o] = 0;
    v->idx[o] = i;
}
static inline void il_node(int* node, int a, int b, int* bins) {
    const int s = *node;
    {   // v0.13: oscillator 2's term (B[2] != 0 since it is strobed at tick 4) can take this sum past 32 bits with both
        // layers boosted into the soft knee: floor((x + y) / 2^15) as ((x >> 1) + (y >> 1) + (x & y & 1)) >> 14, exactly
        const int x = s * IL_NODE_B[0] + a * IL_NODE_B[1], y = b * IL_NODE_B[2];
        bins[0] = ((x >> 1) + (y >> 1) + (x & y & 1)) >> 14;
    }
    bins[1] = (s * IL_NODE_B[3] + a * IL_NODE_B[4] + b * IL_NODE_B[5]) >> 15;
    bins[2] = (s * IL_NODE_B[6] + a * IL_NODE_B[7] + b * IL_NODE_B[8]) >> 15;
    *node = (s * IL_NODE_E[0] + a * IL_NODE_E[1] + b * IL_NODE_E[2]) >> 15;
}

// What a note-on does: both oscillators from their layers' start; the line and the filter keep ringing (the Mirage's do).
static inline void il_begin(IlVoice* v, int quiet, il_u32 start0, il_u32 start1) {
    v->idx[0] = start0; v->idx[1] = start1; v->frac[0] = v->frac[1] = 0; v->on[0] = 1; v->dir[0] = v->dir[1] = 1;
    v->sounding = 1; v->gain = v->gain_to = quiet ? 0 : 32767; v->low = 0;
    v->bi = 3;                                                // the DOC's next frame starts with the note
    // v0.13: oscillator 2 halted for 4 or 5 DOC frames (5 with p = 105 / 256 = 0.41), then it starts at start1
#ifndef IL_SAME_VOICES
    il_u32& ser = il_osc2[il_vno];
#else
    il_u32& ser = v->spare[5];
#endif
    ser = ser * 1664525u + 1013904223u;
    v->on[1] = 0; v->spare[4] = 3u * (4u + ((ser >> 24) < 105u ? 1u : 0u));   // in output samples (3 a frame)
}

// v0.4: where a note starts in a layer, and its way: BWD and PP BWD from the last frame played, backwards.
static inline il_u32 il_start_of(const IlLayer* L) {
    if (L->mode != IL_BWD && L->mode != IL_PPB) return L->play_start;
    const il_u32 end = L->play_end && L->play_end < L->frames ? L->play_end : L->frames;
    return end > 0 ? end - 1u : 0u;
}
static inline int il_dir_of(const IlLayer* L) { return L->mode == IL_BWD || L->mode == IL_PPB ? -1 : 1; }

// v0.4: an oscillator's value (Q14) at its layer's level g (Q15, mix x volume). Up to 32767 as v0.3; over it (a boost)
// a soft knee from 1.5 to 2.5 of full scale, which also keeps the voice line's sums inside 32 bits (|a|, |b| <= 40,960).
static inline int il_soft(int y) {
    const int k = 24576;                                      // 1.5, Q14
    if (y > k) return k + (il_tanh22((y - k) << 8) >> 8);     // + tanh(y - 1.5): up to 2.5
    if (y < -k) return -k - (il_tanh22((-y - k) << 8) >> 8);
    return y;
}
static inline int il_lvl(int x, int g) {
    if (g <= 32767) return (x * g) >> 15;                     // v0.3's
    return il_soft((x * (g >> 4)) >> 11);                     // |x| <= 16,256, g >> 4 <= 32,458
}
// v0.4: the mix's weight (Q15) at a VOLUME (index into IL_VOL, 49 = 0 dB): up to 15.85 x (Q15, past 32767)
static inline int il_weight(int w, int vol) {
    if (vol == 49) return w;
    return (int)(((il_u32)w * ((il_u32)IL_VOL[il_clamp(vol, 0, 73)] >> 3)) >> 12);   // w <= 32767, IL_VOL >> 3 <= 64,916
}
// v0.4: a position step (16.16 a DOC frame) moved by TUNE, -1200..1200 cents: the ratio 2^(c / 1200) as semitones
// (IL_SEMI) x cents (IL_CENT), Q30, then the step times it, rounded (within half a unit of the step: its own grain).
static inline il_u32 il_tune(il_u32 inc, int cents) {
    if (cents == 0) return inc;
    const int x = il_clamp(cents, -1200, 1200) + 1250;        // 50..2450
    const int s = (x * 5243) >> 19;                           // x / 100 for 50..2450 (checked over the range): 0..24
    const il_u32 r = il_mulhi(IL_SEMI[s], IL_CENT[x - 100 * s]);   // Q31 x Q31 >> 32: Q30, 0.5..2
    if (inc < (1u << 24)) return (il_mulhi(inc << 8, r) + 32u) >> 6;
    return il_mulhi(inc, r) << 2;
}

static inline int il_bn(int b) {                             // v0.19: oscillator 2 at its layer's full scale
    const int y = (b * il_mod.nq) >> 8;
    return y > 16256 ? 16256 : (y < -16384 ? -16384 : y);
}
// v0.18: one DOC frame with the modulation on (il_mod.on): oscillator 2 first, its value moves oscillator 1's step
// (FM) or its sound (RING, AM), its wrap restarts oscillator 1 (SYNC); then the line. Every PLAY MODE and boost (C).
static inline void il_frame_mod(IlVoice* v, const IlLayer* L0, const IlLayer* L1, il_u32 inc0, il_u32 inc1, int ga, int gb, int stereo) {
    int al, ar, bl, br;
    const il_u32 i1 = v->idx[1]; const int d1 = v->dir[1], on1 = v->on[1] && L1->frames;
    il_osc<1>(v, 1, L1, inc1, &bl, &br);
    const int amt = il_mod.amt;
    int bn = 0, brn = 0;
    if (il_mod.type != IL_MOD_SYNC) { bn = il_bn(bl); brn = il_bn(br); }   // v0.19: the modulator at full scale
    if (il_mod.type == IL_MOD_FM) {                            // v0.19: inc0 + osc2 x amount x 8 x inc1 (kq x bn >> 2), held >= 0
        const int s = (int)inc0 + ((il_mod.kq * bn) >> 2);
        inc0 = s > 0 ? (il_u32)s : 0u;
    }
    il_osc<1>(v, 0, L0, inc0, &al, &ar);
    if (il_mod.type == IL_MOD_SYNC && on1) {                    // osc 2 jumped back (its loop), or turned (ping-pong)
        const int pp = L1->mode == IL_PPF || L1->mode == IL_PPB;
        const int wrapped = pp ? v->dir[1] != d1 : (L1->mode == IL_BWD ? v->idx[1] > i1 : v->idx[1] < i1);
        if (wrapped && L0->frames) { v->idx[0] = il_mod.start0; v->frac[0] = 0; v->on[0] = 1; v->dir[0] = il_mod.dir0; }
    } else if (il_mod.type == IL_MOD_RING) {                    // from osc 1 to osc 1 x osc 2 (Q14 x Q14 >> 14)
        al += ((((al * bn) >> 14) - al) * amt) >> 15;
        ar += ((((ar * brn) >> 14) - ar) * amt) >> 15;
    } else if (il_mod.type == IL_MOD_AM) {                      // osc 2's byte (0..255) as osc 1's volume; osc 2 fades out
        const int gl = 32768 - amt + ((amt * ((bn >> 7) + 128)) >> 8), gr = 32768 - amt + ((amt * ((brn >> 7) + 128)) >> 8);
        al = (al * gl) >> 15; ar = (ar * gr) >> 15;
        bl = (bl * (32768 - amt)) >> 15; br = (br * (32768 - amt)) >> 15;
    }
    il_node(&v->node[0], il_lvl(al, ga), il_lvl(bl, gb), v->bin[0]);
    if (stereo) il_node(&v->node[1], il_lvl(ar, ga), il_lvl(br, gb), v->bin[1]);
}

// The sample loop of a block, the states held in locals (STEREO: a second line, filter and coupling for the right).
// v0.4: PLAIN 1 when both layers play FWD or TRIG at no boost: v0.3's loop as it was (no cost at the defaults); 0 looks
// at the PLAY MODEs and the levels.
// v0.8: a mono block without a fade in two passes (no change to the sound, the same output to the bit):
// 1. the DOC and the voice line, a DOC frame (3 samples) a turn: the line's values go into the odd words of out;
// 2. the filter, the coupling and the output, a sample a turn with no frame test (il_filt_m: by hand in Blackfin
//    assembly on the unit, illusions_filt_bfin.h; this C everywhere else and as its reference).
struct IlFiltArgs { IlCem* f; int* ac; const IlCoef* c; int* out; int n; int gain; const short* tanh; const short* corr; int* work; };   // work: the asm's 22 words
static inline void il_filt_c(const IlFiltArgs* a) {
    IlCem f; il_copy(&f, a->f, sizeof f);
    const IlCoef* c = a->c; int ac = *a->ac; int* o = a->out; const int gain = a->gain;
    for (int k = 0; k < a->n; ++k, o += 2) {
        const int y = il_cem(&f, c, o[1]);                    // Q26, within +-2
        int d = il_shl(y, 3) - ac; ac += ((d >> 11) * IL_C_AC) >> 11;   // Q29: C182 into 15k
        d = d > ((1 << 29) - 1) ? (1 << 29) - 1 : (d < -(1 << 29) ? -(1 << 29) : d);
        const int l = gain == 32767 ? il_shl(d, 2) : il_shl((d >> 14) * gain, 1);
        o[0] = l; o[1] = l;
    }
    il_copy(a->f, &f, sizeof f); *a->ac = ac;
}
#if defined(__bfin__) && defined(IL_ASM)
extern "C" void il_filt_m(const IlFiltArgs* a);              // illusions_filt_bfin.h
// the offsets the asm reads (IlVoice, IlCoef, IlFiltArgs; IlLineArgs below)
static_assert(__builtin_offsetof(IlVoice, idx) == 0 && __builtin_offsetof(IlVoice, frac) == 8 && __builtin_offsetof(IlVoice, on) == 16
              && __builtin_offsetof(IlVoice, node) == 24 && __builtin_offsetof(IlVoice, bin) == 32 && __builtin_offsetof(IlVoice, dir) == 144,
              "illusions_filt_bfin.h reads IlVoice at these offsets");
static_assert(__builtin_offsetof(IlCoef, gm) == 0 && __builtin_offsetof(IlCoef, sh) == 4 && __builtin_offsetof(IlCoef, in11) == 8
              && __builtin_offsetof(IlCoef, km) == 12 && __builtin_offsetof(IlCoef, ksh) == 16 && sizeof(IlCem) == 32,
              "illusions_filt_bfin.h reads IlCoef and IlCem at these offsets");
static_assert(__builtin_offsetof(IlFiltArgs, n) == 16 && __builtin_offsetof(IlFiltArgs, gain) == 20 && __builtin_offsetof(IlFiltArgs, corr) == 28 && __builtin_offsetof(IlFiltArgs, work) == 32,
              "illusions_filt_bfin.h reads IlFiltArgs at these offsets");
#define IL_FILT(a) il_filt_m(a)
#else
#define IL_FILT(a) il_filt_c(a)
#endif
// v0.8: the DOC and the voice line of a run of whole DOC frames, PLAIN (both layers FWD or TRIG, no boost), mono: what
// il_osc<0> twice and il_node do a frame. Each oscillator's layer read once a block into IlOscArgs. On the unit by hand
// in Blackfin assembly (il_line_m, illusions_filt_bfin.h), this C elsewhere and as its reference.
// The args in the order the asm reads them (the offsets are its own: keep them). lim: loop_end with a loop, else the end.
struct IlLineArgs {
    IlVoice* v; int* x; int nfr; int ga, gb;                  // 0, 4, 8, 12, 16
    il_u32 lim[2], inc[2], frames[2];                         // 20, 28, 36
    const unsigned char* data[2];                             // 44
    il_u32 loop[2], span[2];                                  // 52, 60
    int coef[6];                                              // 68: the node's coefficients in pairs, the asm's own
    // v0.8, the PLAY MODEs (il_line_x): 0 FWD / TRIG, 1 BWD, 2 ping-pong; BWD's loop start and play start; ping-pong's
    // lo and hi, and a span of one frame (deg: it stays at degp)
    il_u32 cls[2]; int ls[2], ps[2], lo[2], hi[2], deg[2], degp[2];   // 92, 100, 108, 116, 124, 132, 140
    const IlLayer* L[2];                                      // 148: the C version's
    int g4[2]; const short* tanh;                             // 156, 164: a boost's level >> 4 (il_lvl), the tanh table's centre
    il_u32 xb[2], xn[2], xq[2], xbk[2];                       // 168, 176, 184, 192: v0.10, the loop's crossfade (IlLayer's)
    int sel;                                                  // 200: v0.10, il_line_m's loop: 3 x state 0 + state 1 (0 no loop, 1 loop, 2 loop + crossfade)
    // v0.18, il_line_mod (oscillator 2 modulating oscillator 1, il_mod's): the type, the amount Q15, amount >> 8, 32768 -
    // amount, oscillator 1's start and way (SYNC), a boost (a level over 32767); then the asm's own words (FM's step,
    // SYNC's oscillator 2 position, way and on before its step)
    int mtype, mamt, mnq, mamc; il_u32 mstart0; int mdir0, mboost;   // 204 .. 228 (mtype: the asm's loop, type + 4 fast + 8 boost; v0.19 mnq: il_mod.nq)
    int mfast, mkq;                                           // 232: the fast loops (both FWD / TRIG, no crossfade); 236: v0.19, FM's kq
    int mw[5];                                                // 240: the asm's own words
    // v0.25: fwdbwd's turn crossfade (IlLayer's pn / pq): on (either length), the lengths at lo and hi, 2^24 / them
    int pz[2]; il_u32 pnl[2], pnh[2], pql[2], pqh[2];         // 260, 268, 276, 284, 292
    // v0.50, il_osc_m's: the voice + 4 o, where the values go, the step's place and its advance (4: a step a frame), SYNC's list
    // of jumps back, the frames; its own two words
    il_u32* ov[2]; short* oo[2]; const il_u32* oi[2]; int os[2]; il_u32* ol[2]; int on[2]; int ow[4];   // 300 .. 340, 348
};
static inline void il_osc_args(IlLineArgs* a, int o, const IlLayer* L, il_u32 inc) {
    a->data[o] = L->data; a->frames[o] = L->frames; a->inc[o] = inc; a->loop[o] = L->loop_end > L->loop_start;
    a->span[o] = L->loop_end - L->loop_start;
    const il_u32 end = L->play_end && L->play_end < L->frames ? L->play_end : L->frames;
    a->lim[o] = a->loop[o] ? L->loop_end : end;
    a->cls[o] = L->mode == IL_BWD ? 1u : (L->mode == IL_PPF || L->mode == IL_PPB) ? 2u : 0u;
    a->ls[o] = (int)L->loop_start; a->ps[o] = (int)L->play_start;
    a->lo[o] = a->loop[o] ? (int)L->loop_start : (int)L->play_start; a->hi[o] = a->loop[o] ? (int)L->loop_end - 1 : (int)end - 1;
    a->deg[o] = a->hi[o] <= a->lo[o]; a->degp[o] = a->lo[o] > 0 ? a->lo[o] : 0;
    a->L[o] = L;
    a->xb[o] = L->xb; a->xn[o] = L->xn; a->xq[o] = L->xq; a->xbk[o] = L->xbk;
    a->pz[o] = (int)(L->pn[0] | L->pn[1]);                   // v0.25 (only a fwdbwd layer with a loop of 2 frames or more has one)
    a->pnl[o] = L->pn[0]; a->pnh[o] = L->pn[1];               // (0 without one: il_line_x's turn loop reads them for both)
    if (a->pz[o]) { a->pql[o] = L->pq[0]; a->pqh[o] = L->pq[1]; }
}
// the same frames with the PLAY MODEs (not PLAIN, no boost: both levels <= 32767): il_osc<1> and il_node, as il_run's
static inline void il_line_x_c(const IlLineArgs* a) {
    IlVoice* v = a->v; int* x = a->x;
    for (int n = 0; n < a->nfr; ++n, x += 6) {
        int al, ar, bl, br;
        il_osc<1>(v, 0, a->L[0], a->inc[0], &al, &ar);
        il_osc<1>(v, 1, a->L[1], a->inc[1], &bl, &br);
        il_node(&v->node[0], il_lvl(al, a->ga), il_lvl(bl, a->gb), v->bin[0]);
        x[0] = v->bin[0][0]; x[2] = v->bin[0][1]; x[4] = v->bin[0][2];
    }
}
static inline int il_osc_c(IlVoice* v, int o, const IlLineArgs* a) {   // il_osc<0>, mono
    if (!v->on[o] || a->frames[o] == 0) return 0;
    il_u32 i = v->idx[o];
    if (i >= a->frames[o]) { v->on[o] = 0; return 0; }
    int val = il_shl((int)a->data[o][i] - 128, 7);
    if (a->xn[o] && (il_u32)(i - a->xb[o]) < a->xn[o]) {      // v0.10: the crossfade (FWD here: toward i - span)
        const il_u32 w = ((i - a->xb[o]) * a->xq[o]) >> 8;
        val = il_xmix(a->data[o][i], a->data[o][i - a->span[o]], w);
    }
    const il_u32 f = v->frac[o] + a->inc[o];
    i += f >> 16; v->frac[o] = f & 0xffffu;
    if (a->loop[o]) { while (i >= a->lim[o]) i -= a->span[o]; }
    else if (i >= a->lim[o]) v->on[o] = 0;
    v->idx[o] = i;
    return val;
}
static inline void il_line_c(const IlLineArgs* a) {
    IlVoice* v = a->v; int* x = a->x;
    for (int n = 0; n < a->nfr; ++n, x += 6) {
        const int al = il_osc_c(v, 0, a), bl = il_osc_c(v, 1, a);
        il_node(&v->node[0], (al * a->ga) >> 15, (bl * a->gb) >> 15, v->bin[0]);
        x[0] = v->bin[0][0]; x[2] = v->bin[0][1]; x[4] = v->bin[0][2];
    }
}
// v0.18: the frames with oscillator 2 modulating oscillator 1 (il_mod.on), mono: il_frame_mod a frame (il_line_mod on the
// unit, by hand in Blackfin assembly; this C elsewhere and as its reference). il_mod is filled from the args' m* words.
static inline void il_line_mod_c(const IlLineArgs* a) {
    IlVoice* v = a->v; int* x = a->x;
    for (int n = 0; n < a->nfr; ++n, x += 6) {
        il_frame_mod(v, a->L[0], a->L[1], a->inc[0], a->inc[1], a->ga, a->gb, 0);
        x[0] = v->bin[0][0]; x[2] = v->bin[0][1]; x[4] = v->bin[0][2];
    }
}
static inline void il_mod_args(IlLineArgs* a) {
    a->mtype = il_mod.type; a->mamt = il_mod.amt; a->mnq = il_mod.nq; a->mamc = 32768 - il_mod.amt; a->mkq = il_mod.kq;
    a->mstart0 = il_mod.start0; a->mdir0 = il_mod.dir0; a->mboost = a->ga > 32767 || a->gb > 32767;
    a->mfast = !a->cls[0] && !a->cls[1] && !a->xn[0] && !a->xn[1];   // fast: both FWD / TRIG, no crossfade
    a->mtype = il_mod.type + 4 * a->mfast + 8 * a->mboost;    // the asm's loop (msel): type + 4 fast + 8 boost
}
#if defined(__bfin__) && defined(IL_ASM)
static_assert(__builtin_offsetof(IlLineArgs, lim) == 20 && __builtin_offsetof(IlLineArgs, data) == 44 && __builtin_offsetof(IlLineArgs, span) == 60
              && __builtin_offsetof(IlLineArgs, coef) == 68 && __builtin_offsetof(IlLineArgs, cls) == 92 && __builtin_offsetof(IlLineArgs, degp) == 140
              && __builtin_offsetof(IlLineArgs, g4) == 156 && __builtin_offsetof(IlLineArgs, tanh) == 164 && __builtin_offsetof(IlLineArgs, xb) == 168
              && __builtin_offsetof(IlLineArgs, xbk) == 192 && __builtin_offsetof(IlLineArgs, sel) == 200, "illusions_filt_bfin.h reads IlLineArgs at these offsets");
static_assert(__builtin_offsetof(IlLineArgs, mtype) == 204 && __builtin_offsetof(IlLineArgs, mstart0) == 220 && __builtin_offsetof(IlLineArgs, mboost) == 228
              && __builtin_offsetof(IlLineArgs, mfast) == 232 && __builtin_offsetof(IlLineArgs, mkq) == 236 && __builtin_offsetof(IlLineArgs, mnq) == 212
              && __builtin_offsetof(IlLineArgs, mw) == 240, "il_line_mod reads IlLineArgs at these offsets (v0.18)");
static_assert(__builtin_offsetof(IlLineArgs, pz) == 260 && __builtin_offsetof(IlLineArgs, pnl) == 268 && __builtin_offsetof(IlLineArgs, pnh) == 276
              && __builtin_offsetof(IlLineArgs, pql) == 284 && __builtin_offsetof(IlLineArgs, pqh) == 292 && __builtin_offsetof(IlLineArgs, ov) == 300 && __builtin_offsetof(IlLineArgs, on) == 340 && __builtin_offsetof(IlLineArgs, ow) == 348,
              "il_osc_m reads IlLineArgs at these offsets (v0.50)");
// v0.50: the voice line in passes, each by hand in Blackfin assembly: one oscillator over the frames (il_osc_m), then the other,
// what the modulation does to them, the levels and the node. The same bits as il_line_c / il_line_x_c / il_line_mod_c.
extern "C" void il_osc_m(IlLineArgs* a);                     // a + 4 o
struct IlPass { short *a, *b; int* x; int n, ga, gb; int *node, *bin; int *a32, *b32; const short* tanh; int nq, amt, amc, kq; il_u32 inc0; il_u32* incs; const int* pairs; };
static_assert(__builtin_offsetof(IlPass, node) == 24 && __builtin_offsetof(IlPass, a32) == 32 && __builtin_offsetof(IlPass, nq) == 44 && __builtin_offsetof(IlPass, incs) == 64
              && __builtin_offsetof(IlPass, pairs) == 68, "illusions_filt_bfin.h reads IlPass at these offsets");
struct IlLvl { const short* in; int* out; int n, g, sh; const short* tanh; };
extern "C" void il_node_m(const IlPass* p); extern "C" void il_nodeb_m(const IlPass* p); extern "C" void il_lvl_m(const IlLvl* l);
extern "C" void il_ring_m(const IlPass* p); extern "C" void il_am_m(const IlPass* p); extern "C" void il_fm_m(const IlPass* p);
static short il_va[48], il_vb[48]; static int il_wa[48], il_wb[48]; static il_u32 il_incs[48], il_back[2][52];
static IlPass il_pass = {il_va, il_vb, 0, 0, 0, 0, 0, 0, il_wa, il_wb, IL_TANH + 512, 0, 0, 0, 0, 0, il_incs, IL_NODE_PAIRS};
static inline void il_osc_pass(IlLineArgs* a, int o) { il_osc_m((IlLineArgs*)((char*)a + 4 * o)); }
// nfr frames into a->x, then (extra) one more whose values go to `cut` (the frame the block cuts); the last frame's bins in the voice
static void il_line_p(IlLineArgs* a, int nfr, int extra, int* cut, int mod) {
    IlVoice* v = a->v; IlPass* p = &il_pass; const int n = nfr + extra;
    if (n <= 0) return;
    a->ov[0] = &v->idx[0]; a->ov[1] = &v->idx[1]; a->oo[0] = il_va; a->oo[1] = il_vb; a->oi[0] = &a->inc[0]; a->oi[1] = &a->inc[1];
    a->os[0] = a->os[1] = 0; a->ol[0] = il_back[0]; a->ol[1] = il_back[1]; a->on[0] = a->on[1] = n;
    il_osc_pass(a, 1);
    p->n = n;
    const int type = a->mtype & 3;
    if (mod) { p->nq = a->mnq; p->amt = a->mamt; p->amc = a->mamc; p->kq = a->mkq; }
    if (mod && type == IL_MOD_FM) { p->inc0 = a->inc[0]; il_fm_m(p); a->oi[0] = il_incs; a->os[0] = 4; }
    if (mod && type == IL_MOD_SYNC) {                         // oscillator 1 again from its start after each frame where oscillator 2 jumped back
        int at = 0;
        for (const il_u32* q = il_back[1]; q < a->ol[1]; ++q) {
            const int k = n - (int)*q + 1;                    // the frames up to and with that one
            a->oo[0] = il_va + at; a->on[0] = k - at; a->ol[0] = il_back[0]; il_osc_pass(a, 0); at = k;
            if (a->frames[0]) { v->idx[0] = a->mstart0; v->frac[0] = 0; v->on[0] = 1; v->dir[0] = a->mdir0; }
        }
        a->oo[0] = il_va + at; a->on[0] = n - at; a->ol[0] = il_back[0];
    }
    il_osc_pass(a, 0);
    if (mod && type == IL_MOD_RING) il_ring_m(p);
    if (mod && type == IL_MOD_AM) il_am_m(p);
    p->node = &v->node[0]; p->bin = v->bin[0]; p->x = a->x; p->n = nfr;
    if (a->ga > 32767 || a->gb > 32767) {
        IlLvl l; l.tanh = IL_TANH + 512; l.n = n;
        l.in = il_va; l.out = il_wa; l.g = a->ga > 32767 ? a->g4[0] : a->ga; l.sh = a->ga > 32767 ? 11 : 15; il_lvl_m(&l);
        l.in = il_vb; l.out = il_wb; l.g = a->gb > 32767 ? a->g4[1] : a->gb; l.sh = a->gb > 32767 ? 11 : 15; il_lvl_m(&l);
        p->a32 = il_wa; p->b32 = il_wb;
        if (nfr) il_nodeb_m(p);
        if (extra) { p->a32 = il_wa + nfr; p->b32 = il_wb + nfr; p->x = cut; p->n = 1; il_nodeb_m(p); }
    } else {
        p->ga = a->ga; p->gb = a->gb; p->a = il_va; p->b = il_vb;
        if (nfr) il_node_m(p);
        if (extra) { p->a = il_va + nfr; p->b = il_vb + nfr; p->x = cut; p->n = 1; il_node_m(p); p->a = il_va; p->b = il_vb; }
    }
}
#else
#define IL_LINE(a) il_line_c(a)
#define IL_LINE_X(a) il_line_x_c(a)
#define IL_LINE_B(a) il_line_x_c(a)
#define IL_LINE_MOD(a) il_line_mod_c(a)
#define IL_LINE_BF(a) il_line_x_c(a)
#endif
#if defined(__bfin__) && defined(IL_ASM)
// only what il_osc_m reads for this layer's way of playing (il_osc_args fills all of it)
static inline void il_osc_args_m(IlLineArgs* a, int o, const IlLayer* L, il_u32 inc) {
    const int loop = L->loop_end > L->loop_start;
    const il_u32 end = L->play_end && L->play_end < L->frames ? L->play_end : L->frames;
    a->data[o] = L->data; a->frames[o] = L->frames; a->inc[o] = inc; a->loop[o] = (il_u32)loop; a->span[o] = L->loop_end - L->loop_start;
    a->xn[o] = L->xn; a->xb[o] = L->xb; a->xq[o] = L->xq;
    if (L->mode == IL_FWD || L->mode == IL_TRIG) { a->cls[o] = 0; a->lim[o] = loop ? L->loop_end : end; return; }
    if (L->mode == IL_BWD) { a->cls[o] = 1; a->ls[o] = (int)L->loop_start; a->ps[o] = (int)L->play_start; return; }
    a->cls[o] = 2; a->lo[o] = loop ? (int)L->loop_start : (int)L->play_start; a->hi[o] = loop ? (int)L->loop_end - 1 : (int)end - 1;
    a->deg[o] = a->hi[o] <= a->lo[o]; a->degp[o] = a->lo[o] > 0 ? a->lo[o] : 0;
    a->pz[o] = (int)(L->pn[0] | L->pn[1]); a->pnl[o] = L->pn[0]; a->pnh[o] = L->pn[1];
    if (a->pz[o]) { a->pql[o] = L->pq[0]; a->pqh[o] = L->pq[1]; }
}
static il_u32 il_ready_gen;                                  // v0.51: the layers' number (IlBlock's gen), 0: not kept
static void il_run_u(IlVoice* v, const IlCoef* c, const IlLayer* L0, const IlLayer* L1, il_u32 inc0, il_u32 inc1, int ga, int gb, int* out, int frames) {
    static IlLineArgs la; static int cut[6]; static int work[25];
    int bi = v->bi; int* x = out + 1; int* const xe = out + 2 * frames; const int* b = v->bin[0];
    while (bi < 3 && x < xe) { *x = b[bi++]; x += 2; }       // the end of a DOC frame begun in the last block
    if (x < xe) {
        const int left = (int)(xe - x + 1) >> 1, nfr = (int)(((il_u32)left * 0xAAABu) >> 17), rest = left - 3 * nfr;   // samples; whole frames; the cut one's
        la.v = v; la.x = x; la.ga = ga; la.gb = gb; la.g4[0] = ga >> 4; la.g4[1] = gb >> 4;
        {   static il_u32 la_gen;                             // v0.51: the layers' part only when they are others than last time
            if (!il_ready_gen || la_gen != il_ready_gen) { il_osc_args_m(&la, 0, L0, inc0); il_osc_args_m(&la, 1, L1, inc1); la_gen = il_ready_gen; }
            else { la.inc[0] = inc0; la.inc[1] = inc1; } }
        if (il_mod.on) { la.mtype = il_mod.type; la.mamt = il_mod.amt; la.mnq = il_mod.nq; la.mamc = 32768 - il_mod.amt; la.mkq = il_mod.kq; la.mstart0 = il_mod.start0; la.mdir0 = il_mod.dir0; }
        il_line_p(&la, nfr, rest > 0, cut, il_mod.on);
        x += 6 * nfr;
        if (rest > 0) { bi = 0; while (x < xe) { *x = b[bi++]; x += 2; } }
    }
    v->bi = bi;
    IlFiltArgs a; a.f = &v->cem[0]; a.ac = &v->ac[0]; a.c = c; a.out = out; a.n = frames; a.gain = v->gain;
    a.tanh = (const short*)(IL_TANH12 + 512); a.corr = (const short*)IL_CORR12; a.work = work;
    il_filt_m(&a);
}
template <int PLAIN>
static inline void il_run_m(IlVoice* v, const IlCoef* c, const IlLayer* L0, const IlLayer* L1, il_u32 inc0, il_u32 inc1,
                            int ga, int gb, int* out, int frames) { il_run_u(v, c, L0, L1, inc0, inc1, ga, gb, out, frames); }
#else
template <int PLAIN>
static inline void il_run_m(IlVoice* v, const IlCoef* c, const IlLayer* L0, const IlLayer* L1, il_u32 inc0, il_u32 inc1,
                            int ga, int gb, int* out, int frames) {
    int bi = v->bi; int* x = out + 1; int* const xe = out + 2 * frames; const int* b = v->bin[0];
    static IlLineArgs la;                                     // (not on the stack: the audio thread's render only, a voice at a time)
    {
        while (bi < 3 && x < xe) { *x = b[bi++]; x += 2; }   // the end of a DOC frame begun in the last block
        const int nfr = (int)(((il_u32)(xe - x + 1) * 0xAAABu) >> 18);   // whole frames: samples / 3 (samples <= 2^15)
        if (nfr > 0 || il_mod.on) {
            la.v = v; la.x = x; la.nfr = nfr; la.ga = ga; la.gb = gb;
            il_osc_args(&la, 0, L0, inc0); il_osc_args(&la, 1, L1, inc1);
            la.g4[0] = ga >> 4; la.g4[1] = gb >> 4; la.tanh = IL_TANH + 512;
            la.sel = 3 * (la.loop[0] ? (la.xn[0] ? 2 : 1) : 0) + (la.loop[1] ? (la.xn[1] ? 2 : 1) : 0);
            if (il_mod.on) il_mod_args(&la);                  // v0.18: oscillator 2 modulating oscillator 1
        }
        if (nfr > 0) {
            if (il_mod.on) IL_LINE_MOD(&la);                  // v0.18
            else if (PLAIN) IL_LINE(&la);                     // FWD / TRIG, no boost
            else if (ga <= 32767 && gb <= 32767) IL_LINE_X(&la);   // the PLAY MODEs, no boost
            else if (!la.cls[0] && !la.cls[1] && !la.xn[0] && !la.xn[1]) IL_LINE_BF(&la);   // v0.18: a boost, FWD / TRIG, no crossfade
            else IL_LINE_B(&la);                              // a boost (VOLUME over 0 dB)
            x += 6 * nfr;
        }
    }
    while (x < xe) {                                          // a frame the block cuts
        if (bi >= 3) {
            if (il_mod.on) { static int cut[6]; la.x = cut + 1; la.nfr = 1; IL_LINE_MOD(&la); }   // v0.18: one frame, the bins in v
            else {
            int al, ar, bl, br;
            il_osc<!PLAIN>(v, 0, L0, inc0, &al, &ar);
            il_osc<!PLAIN>(v, 1, L1, inc1, &bl, &br);
            if (PLAIN) il_node(&v->node[0], (al * ga) >> 15, (bl * gb) >> 15, v->bin[0]);
            else il_node(&v->node[0], il_lvl(al, ga), il_lvl(bl, gb), v->bin[0]);
            }
            if (xe - x >= 6) { x[0] = b[0]; x[2] = b[1]; x[4] = b[2]; x += 6; continue; }   // a whole DOC frame
            bi = 0;
        }
        while (bi < 3 && x < xe) { *x = b[bi++]; x += 2; }   // a frame cut by the block's edges
    }
    v->bi = bi;
    static int work[22];                                      // (the asm's states and constants: not on the stack either)
    IlFiltArgs a; a.f = &v->cem[0]; a.ac = &v->ac[0]; a.c = c; a.out = out; a.n = frames; a.gain = v->gain; a.tanh = IL_TANH + 512; a.corr = IL_CORR; a.work = work;
    IL_FILT(&a);
}

#endif
// v0.50 (from IllusionsDrums v0.8): a fading block made at full gain by the hand-written path, then the fade's ramp over it: the
// same bits as the loop below, which made it before.
struct IlFadeArgs { int* out; int n; int gain; int gain_to; };   // gain: in and out
static inline void il_fade_c(IlFadeArgs* a) {
    int gain = a->gain; const int gain_to = a->gain_to; int* o = a->out;
    for (int k = 0; k < a->n; ++k, o += 2) {
        if (gain != gain_to) {
            gain += gain < gain_to ? 256 : -256;
            if ((gain_to - gain) * (gain_to > gain ? 1 : -1) < 0 || gain < 0 || gain > 32767) gain = gain_to;
        }
        if (gain != 32767) { const int l = il_shl((o[0] >> 16) * gain, 1); o[0] = l; o[1] = l; }
    }
    a->gain = gain;
}
#if defined(__bfin__) && defined(IL_ASM)
extern "C" void il_fade_m(IlFadeArgs* a);                    // illusions_filt_bfin.h
#define IL_FADE(a) il_fade_m(a)
#else
#define IL_FADE(a) il_fade_c(a)
#endif
template <int STEREO, int PLAIN, int FADE>
static inline void il_run(IlVoice* v, const IlCoef* cp, const IlLayer* L0, const IlLayer* L1, il_u32 inc0, il_u32 inc1,
                          int ga, int gb, int* out, int frames) {
    if (!STEREO && !FADE) { il_run_m<PLAIN>(v, cp, L0, L1, inc0, inc1, ga, gb, out, frames); return; }
    if (!STEREO) {                                            // v0.50: the fade over the hand-written path
        IlFadeArgs fa; fa.out = out; fa.n = frames; fa.gain = v->gain; fa.gain_to = v->gain_to;
        v->gain = 32767;
        il_run_m<PLAIN>(v, cp, L0, L1, inc0, inc1, ga, gb, out, frames);
        IL_FADE(&fa); v->gain = fa.gain; return;
    }
    IlCoef c; il_copy(&c, cp, sizeof c);
    IlCem f0, f1; il_copy(&f0, &v->cem[0], sizeof f0); il_copy(&f1, &v->cem[1], sizeof f1);
    int ac0 = v->ac[0], ac1 = v->ac[1], bi = v->bi, gain = v->gain;
    const int gain_to = v->gain_to;
    for (int k = 0; k < frames; ++k) {
        if (bi >= 3 && il_mod.on) { il_frame_mod(v, L0, L1, inc0, inc1, ga, gb, STEREO); bi = 0; }   // v0.18
        else if (bi >= 3) {
            int al, ar, bl, br;
            il_osc<!PLAIN>(v, 0, L0, inc0, &al, &ar);
            il_osc<!PLAIN>(v, 1, L1, inc1, &bl, &br);
            if (PLAIN) {
                il_node(&v->node[0], (al * ga) >> 15, (bl * gb) >> 15, v->bin[0]);
                if (STEREO) il_node(&v->node[1], (ar * ga) >> 15, (br * gb) >> 15, v->bin[1]);
            } else {
                il_node(&v->node[0], il_lvl(al, ga), il_lvl(bl, gb), v->bin[0]);
                if (STEREO) il_node(&v->node[1], il_lvl(ar, ga), il_lvl(br, gb), v->bin[1]);
            }
            bi = 0;
        }
        if (FADE && gain != gain_to) {                        // the fade: 256 a sample, a block from full to nothing
            gain += gain < gain_to ? 256 : -256;
            if ((gain_to - gain) * (gain_to > gain ? 1 : -1) < 0 || gain < 0 || gain > 32767) gain = gain_to;
        }
        int y = il_cem(&f0, &c, v->bin[0][bi]);               // Q26, within +-2
        int d = il_shl(y, 3) - ac0; ac0 += ((d >> 11) * IL_C_AC) >> 11;   // Q29: C182 into 15k
        d = d > ((1 << 29) - 1) ? (1 << 29) - 1 : (d < -(1 << 29) ? -(1 << 29) : d);
        const int l = gain == 32767 ? il_shl(d, 2) : il_shl((d >> 14) * gain, 1);   // Q31 (1.0 of s3: full scale); the fade Q15
        int r = l;
        if (STEREO) {
            y = il_cem(&f1, &c, v->bin[1][bi]);
            d = il_shl(y, 3) - ac1; ac1 += ((d >> 11) * IL_C_AC) >> 11;
            d = d > ((1 << 29) - 1) ? (1 << 29) - 1 : (d < -(1 << 29) ? -(1 << 29) : d);
            r = gain == 32767 ? il_shl(d, 2) : il_shl((d >> 14) * gain, 1);
        }
        out[2 * k] = l; out[2 * k + 1] = r;
        ++bi;
    }
    il_copy(&v->cem[0], &f0, sizeof f0); il_copy(&v->cem[1], &f1, sizeof f1); v->ac[0] = ac0; v->ac[1] = ac1; v->bi = bi; v->gain = gain;
}

// One block of `frames` samples, two channels interleaved (left, right) into out (Q31). A mono layer pair sounds the
// same on both sides (one chain, copied).
static inline void il_render(IlVoice* v, const IlBlock* b, int* out, int frames) {
    if (!v->sounding) { for (int k = 0; k < 2 * frames; ++k) out[k] = 0; return; }
    // pitch: positions a DOC frame for each layer, 16.16
    static IlLayer lay[2];                                    // v0.10: the layers with their crossfade (not on the stack)
    if (!b->ready) {
        il_copy(&lay[0], &b->layer[0], sizeof lay[0]); il_copy(&lay[1], &b->layer[1], sizeof lay[1]);
        il_xf_of(&lay[0], v, 0); il_xf_of(&lay[1], v, 1);
    }
    const IlLayer* L0 = b->ready ? b->ready : &lay[0]; const IlLayer* L1 = L0 + 1;
#if defined(__bfin__) && defined(IL_ASM)
    il_ready_gen = b->ready ? b->gen : 0u;
#endif
    // v0.51: the steps, the levels and the filter's coefficients of the block before, while nothing they come from moved
    static IlPre own; IlPre* const P = b->pre ? b->pre : &own;
    if (!b->pre || !b->ready || P->gen != b->gen || P->step != b->step || P->detune != b->detune || P->freq != b->freq || P->res != b->res || P->mix != b->mix
        || P->kc0 != b->kcut[0] || P->kc1 != b->kcut[1] || P->o0 != b->oct[0] || P->o1 != b->oct[1]) {
    const il_u32 inc0 = il_tune(L0->st >= 30 && L0->st <= 99 ? il_mulhi(b->step, IL_PITCH[L0->st - 30]) : 0, b->tune[0]);
    il_u32 inc1 = il_tune(L1->st >= 30 && L1->st <= 99 ? il_mulhi(b->step, IL_PITCH[L1->st - 30]) : 0, b->tune[1]);
    const int note = b->note1 ? b->note1 - 1 : il_note_of(b->step);
    // v0.21 KEYS: each layer's octave (before the detune: an offset in Hz, as on the Mirage, whose halving goes by the
    // note layer 2 sounds at)
    const int o0 = il_clamp(b->oct[0], -4, 4), o1 = il_clamp(b->oct[1], -4, 4);   // v0.22: -4..+4 (was -2..+2)
    il_u32 inc0o = inc0;
    if (o0 > 0) inc0o <<= o0; else if (o0 < 0) inc0o >>= -o0;
    if (o1 > 0) inc1 <<= o1; else if (o1 < 0) inc1 >>= -o1;
    {   // v0.13: the Mirage's detune [33], on oscillator 2's frequency word (x 128 to the 16.16 step), halved under note 52
        int dt = il_clamp(b->detune, 0, 99);
        if (note + 12 * o1 < 52 && dt != 1) dt >>= 1;
        inc1 += (il_u32)dt << 7;
    }
    // the layers' levels (MIX: 0 layer 1 alone, 50 both full, 100 layer 2 alone), Q15
    const int mix = il_clamp(b->mix, 0, 100);
    int wa = mix <= 50 ? 32767 : (100 - mix) * 655, wb = mix >= 50 ? 32767 : mix * 655;
    if (b->kcut[0]) wa = (wa * (32768 - il_clamp(b->kcut[0], 0, 32768))) >> 15;   // v0.21 KEYS: the note's place in the zones
    if (b->kcut[1]) wb = (wb * (32768 - il_clamp(b->kcut[1], 0, 32768))) >> 15;   // (LAYER MIX kept as a trim on top)
    P->ga = il_weight(wa, b->vol[0]); P->gb = il_weight(wb, b->vol[1]);
    // the filter: the Mirage's cutoff code (cutoff x 2, + (note - 24) x tracking / 2), resonance
    const int code = 2 * il_clamp(b->freq, 0, 99) + (((note > 24 ? note - 24 : 0) * il_clamp(b->track, 0, 4)) >> 1);
    il_coef(&P->c, code, b->res);
    P->inc0o = inc0o; P->inc1 = inc1;
    P->gen = b->ready ? b->gen : 0u; P->step = b->step; P->detune = b->detune; P->freq = b->freq; P->res = b->res; P->mix = b->mix;
    P->kc0 = b->kcut[0]; P->kc1 = b->kcut[1]; P->o0 = b->oct[0]; P->o1 = b->oct[1];
    }
    const il_u32 inc0o = P->inc0o, inc1 = P->inc1; const int ga = P->ga, gb = P->gb; const IlCoef* const cp = &P->c;
    const int stereo = (L0->stereo && L0->frames) || (L1->stereo && L1->frames);
    const int kms = 32768 - il_clamp(b->kmcut, 0, 32768);     // v0.21 KEYS: the modulation off / on / following the fade
    il_mod.on = b->mod_amt > 0 && L1->frames && kms > 0;      // v0.18: oscillator 2 modulating oscillator 1
    il_u32 inc0m = inc0o;
    if (il_mod.on) {
        il_mod.type = il_clamp(b->mod_type, 0, IL_MODS - 1); il_mod.amt = (il_clamp(b->mod_amt, 0, 100) * 10486) >> 5;
        if (kms != 32768) il_mod.amt = (il_mod.amt * kms) >> 15;
        il_mod.start0 = il_start_of(L0); il_mod.dir0 = il_dir_of(L0);
        il_mod.nq = (int)(L1->nq > 32767u ? 32767u : L1->nq);   // v0.19: oscillator 2's layer at full scale
        {   // v0.19: FM's index, up to 8 x oscillator 2's step: kq = inc1 x amt x 8 / 2^27 (inc1 x (amt << 8) / 2^32)
            const il_u32 k = il_mulhi(inc1, (il_u32)il_mod.amt << 8);
            il_mod.kq = (int)(k > 32767u ? 32767u : k);
        }
        if (il_mod.type == IL_MOD_SYNC) {
            int c = il_clamp(b->mod_amt, 0, 100) * 24;
            if (kms != 32768) c = (c * kms) >> 15;            // v0.21
            inc0m = il_tune(il_tune(inc0o, c > 1200 ? 1200 : c), c > 1200 ? c - 1200 : 0);
        }
    }
    v->gain_to = b->quiet ? 0 : 32767;
    const int plain = (L0->mode == IL_FWD || L0->mode == IL_TRIG) && (L1->mode == IL_FWD || L1->mode == IL_TRIG) && ga <= 32767 && gb <= 32767;
    const int fade = v->gain != v->gain_to;
#define IL_RUN(S, PL, O, N) do { if (fade) il_run<S, PL, 1>(v, cp, L0, L1, inc0m, inc1, ga, gb, O, N); else il_run<S, PL, 0>(v, cp, L0, L1, inc0m, inc1, ga, gb, O, N); } while (0)
#define IL_RUNS(O, N) do { if (stereo) { if (plain) IL_RUN(1, 1, O, N); else IL_RUN(1, 0, O, N); } else { if (plain) IL_RUN(0, 1, O, N); else IL_RUN(0, 0, O, N); } } while (0)
    // v0.13: while oscillator 2 waits for its start, the block runs in two parts: the waiting samples (whole DOC frames
    // from the note's start), then oscillator 2 starts (at its layer's start) and the rest runs
    int done = 0;
    if (v->spare[4]) {
        const int n1 = (int)v->spare[4] < frames ? (int)v->spare[4] : frames;
        IL_RUNS(out, n1);
        v->spare[4] -= (il_u32)n1; done = n1;
        if (!v->spare[4]) v->on[1] = 1;
    }
    if (done < frames) IL_RUNS(out + 2 * done, frames - done);
#undef IL_RUNS
#undef IL_RUN
    // v0.6: at rest when nothing more can come out: both oscillators stopped (or their layer empty), the block's output
    // and every state of the line, the filter and the coupling under 2^-13 of full scale (-78 dB; the fixed point leaves
    // a DC rest of about -85 dB: the line's node holds at -1). The states are cleared and render skips the voice (silence)
    // until the next note (il_begin).
    if ((!v->on[0] || L0->frames == 0) && (!v->on[1] || L1->frames == 0) && !v->spare[4]) {
        const int T31 = 1 << 18, T26 = 1 << 13, T14 = 2, T29 = 1 << 16;
        int rest = 1;
        for (int k = 0; k < 2 * frames && rest; ++k) if (out[k] > T31 || out[k] < -T31) rest = 0;
        for (int ch = 0; ch < 2 && rest; ++ch) {
            for (int i = 0; i < 4; ++i) if (v->cem[ch].s[i] > T26 || v->cem[ch].s[i] < -T26) rest = 0;
            if (v->node[ch] > T14 || v->node[ch] < -T14 || v->ac[ch] > T29 || v->ac[ch] < -T29) rest = 0;
        }
        // v0.51: at a few FREQ and notes with RESO over 31 the fixed point keeps a murmur of about -80 dB going for ever: at
        // rest too once 0.5 s in a row stayed under low_lim (-76 dB after OUTPUT). A whistle that is heard goes on.
        if (!rest && b->low_lim) {
            int low = 1;
            for (int k = 0; k < 2 * frames && low; ++k) if (out[k] > b->low_lim || out[k] < -b->low_lim) low = 0;
            v->low = low ? v->low + 1u : 0u;
            if (v->low >= (il_u32)IL_LOW_BLOCKS) rest = 1;
        }
        if (rest) {
            for (int ch = 0; ch < 2; ++ch) {
                for (int i = 0; i < 4; ++i) v->cem[ch].s[i] = v->cem[ch].t[i] = 0;
                v->node[ch] = v->ac[ch] = 0; v->bin[ch][0] = v->bin[ch][1] = v->bin[ch][2] = 0;
            }
            v->sounding = 0;
        }
    }
}

// v0.21 (Krikor) KEYS: the two layers across the keys. A note's place (its note at its start, latched: a bend or a glide
// never moves it across the zones): layer 1 alone under the fade, layer 2 alone over it, an equal-power crossfade
// between (layer 1 cos, layer 2 sin of the fade's quarter turn). The fade: xfade semitones centred on split + offset
// (lo = split + offset - xfade / 2, hi = lo + xfade); xfade 0: layer 2 from split + offset up. The modulation: 0 on
// (unchanged), 1 off (none on any note), 2 follows the fade: none under it, rising to full at 65 % of it, full over it.
// Worked out when the note or a value changes (one division), kept in the voice (keys[1..4]).
static const unsigned short IL_QSIN[65] = {0, 804, 1608, 2411, 3212, 4011, 4808, 5602, 6393, 7180, 7962, 8740, 9512, 10279, 11039,
    11793, 12540, 13279, 14010, 14733, 15447, 16151, 16846, 17531, 18205, 18868, 19520, 20160, 20788, 21403, 22006, 22595,
    23170, 23732, 24279, 24812, 25330, 25833, 26320, 26791, 27246, 27684, 28106, 28511, 28899, 29269, 29622, 29957, 30274,
    30572, 30853, 31114, 31357, 31581, 31786, 31972, 32138, 32286, 32413, 32522, 32610, 32679, 32729, 32758, 32767};   // sin(i / 64 x pi / 2), Q15
static inline int il_qsin(il_u32 t16) {                     // t in Q16, 0..65536: sin(t x pi / 2), Q15 (32768 at 1)
    if (t16 >= 65536u) return 32768;
    const il_u32 i = t16 >> 10, f = t16 & 1023u;
    return (int)IL_QSIN[i] + (((int)IL_QSIN[i + 1] - (int)IL_QSIN[i]) * (int)f >> 10);
}
enum { IL_KMOD_ON = 0, IL_KMOD_OFF = 1, IL_KMOD_FOLLOW = 2 };
// v0.24 (Krikor): the return at key-up: a vel page's red knob 0 off, 1..127 the time (10 ms .. ~9.5 s, even in log) the
// note takes after its key is let go to glide back: vel mix to the other layer (layer 2's share s -> 1 - s), vel det and
// vel mod to the knob's own value (the offset -> 0). A 16-bit place a voice and page, this much further each block of
// 128 frames at 88.2 kHz (65536 / (time x 689.06), rounded).
static const unsigned short IL_RET_INC[128] = {0, 9511, 9004, 8523, 8068, 7638, 7231, 6845, 6480, 6134, 5807, 5497, 5204, 4926, 4663, 4415, 4179, 3956, 3745, 3545, 3356, 3177, 3008, 2847, 2695, 2551, 2415, 2287, 2165, 2049, 1940, 1836, 1738, 1646, 1558, 1475, 1396, 1322, 1251, 1184, 1121, 1061, 1005, 951, 900, 852, 807, 764, 723, 684, 648, 613, 581, 550, 520, 493, 466, 441, 418, 396, 375, 355, 336, 318, 301, 285, 270, 255, 242, 229, 216, 205, 194, 184, 174, 165, 156, 147, 140, 132, 125, 118, 112, 106, 100, 95, 90, 85, 81, 76, 72, 68, 65, 61, 58, 55, 52, 49, 47, 44, 42, 40, 37, 35, 34, 32, 30, 28, 27, 26, 24, 23, 22, 20, 19, 18, 17, 16, 16, 15, 14, 13, 13, 12, 11, 11, 10, 10};
// v0.23 (Krikor) VEL: a note's velocity (0..127, taken once at its start) against a page's split and fade, Q16 (0..65536):
// 0 under the fade, 65536 over it, an even ramp between (the fade centred on the split; fade 0: 65536 from the split up).
// One division, at a note's start only. (v0.24: v0.23's velocity band "return" dropped, Krikor)
// v0.35 (Krikor): the fade's OFFSET from the split (-64..+64 velocities, VEL's shift + ochre), as KEYMAP's.
static inline il_u32 il_vel_t(int vel, int split, int xfade, int offset) {
    vel = il_clamp(vel, 0, 127); split = il_clamp(split, 0, 127); xfade = il_clamp(xfade, 0, 127); offset = il_clamp(offset, -64, 64);
    const int lo = split + offset - (xfade >> 1), hi = lo + xfade;
    if (xfade == 0) return vel >= split + offset ? 65536u : 0u;
    if (vel >= hi) return 65536u;
    if (vel <= lo) return 0u;
    return il_udiv((il_u32)(vel - lo) << 16, (il_u32)xfade);
}
static inline void il_keys_of(IlVoice* v, int note, int split, int xfade, int offset, int kmod) {
    split = il_clamp(split, 0, 127); xfade = il_clamp(xfade, 0, 48); offset = il_clamp(offset, -24, 24); kmod = il_clamp(kmod, 0, 2);
    const il_u32 key = 0x80000000u | ((il_u32)note << 24) | ((il_u32)split << 16) | ((il_u32)xfade << 9) | ((il_u32)(offset + 24) << 2) | (il_u32)kmod;
    if (v->keys[1] == key) return;
    v->keys[1] = key;
    const int lo = split + offset - (xfade >> 1), hi = lo + xfade;
    il_u32 t = 0, t65 = 0;                                    // the place in the fade, Q16; and against 65 % of it
    if (xfade == 0) t = t65 = note >= split + offset ? 65536u : 0u;
    else if (note >= hi) t = t65 = 65536u;
    else if (note > lo) {
        t = il_udiv((il_u32)(note - lo) << 16, (il_u32)xfade);
        t65 = il_udiv((il_u32)(note - lo) * 6553600u, (il_u32)xfade * 65u);   // (n - lo) / (0.65 xfade), Q16
        if (t65 > 65536u) t65 = 65536u;
    }
    v->keys[2] = (il_u32)il_qsin(65536u - t); v->keys[3] = (il_u32)il_qsin(t);
    v->keys[4] = kmod == IL_KMOD_OFF ? 0u : kmod == IL_KMOD_FOLLOW ? (t65 >= 65536u ? 32768u : t65 >> 1) : 32768u;
}

// ---------------------------------------------------------------- the import
// The Mirage's sampling path, in fixed point at the analog rate 117.6 kHz (Illusions' own), as Illusions' float classes
// (src/input.cpp, analog.cpp, output.cpp). v0.33 (Krikor, 2026-12-23): three paths, SAMPLING's grey knob (IL_PATH_):
//   MIC    Krikor's choice of 2026-12-17 ("4"): the MIC path with the NE570 held at unity gain (no compression);
//   COMP   the MIC path with the NE570 as the compressor (the Mirage OS's own take; v0.1's, from iop7_import.h);
//   LINE   the Mirage's LINE input: the jack through R51 200k into R52 10k, the filter, C182, the summer, then through R93
//          7.5k into the level shifter (no NE570, no C70).
// Level (SAMPLING's red knob, v0.33e, Krikor 2026-12-23): -12..+12 dB (v0.33f: -12..+18) of input gain on every path, no compensation. LINE is the
// reference: its 0 (+8 dB) is where a 0 dBFS clip starts to clip in the analog stages; MIC's 0 (-25.6 dB at the jack) gives the level LINE gives at 0
// (the uncompressed drum's rms); COMP's 0 is -27.5 dB (v0.33g, Krikor: 6 dB hotter than its match at -33.5). The clipping is the circuit's own (the filter's stages,
// the summer's swing, the NE570's cell and swing, the level shifter's CR6 / CR7 clamp, a soft clamp of p = 8 at 5.6 V); one fixed
// gain before the S/H (IL_IMP_GAIN: a 0 dBFS uncompressed drum at LINE 0 peaks at -3 dB of the codes), then a soft clip in front of the A/D
// (linear to -3 dB, tanh up to 126 codes, IL_SOFTCLIP) so nothing clips digitally past 0. (v0.33c/d: per-level compensations.)
// The MIC path as v0.3-v0.32 (before the compensation):
//   the OP-1's clip, 16 bits at 44.1 kHz -> x 8/3 polyphase resampling (163 taps) to 117.6 kHz
//   -> jack: full scale at 2 V x 10^(L / 20) (v0.3-v0.32: 10^((-26 + drive) / 20), drive 0..30); C72 into R53 + R52 (2.4 Hz);
//      the node is half the jack; the CR9 / CR10 clamp (5 V) is never reached on MIC (under 1 V): left out there; on LINE (v0.33f)
//      it is reached past about +12 (IL_JACKCLAMP)
//   -> voice 8's CEM3328 as the sampling filter (filter G with its stages over +-4, resonance 0): cutoff code 2 x [74] + $5B with
//      [74] = 80 + 12 log2(34 / st) (the plugin's pairing of the input filter with the sample time)
//   -> C182 into 15k (3.2 Hz) -> summer x -3.9k / 15k, its swing (+10.5 / -6.5 V, reached when driven)
//   -> NE570 at unity gain: C80 into R3 (2.4 Hz), the cell's vCell tanh and the op amp's swing (one table)
//   -> C70 into R61 (7.1 Hz) -> level shifter x -18k / 6.8k caught by CR6 / CR7 at 5.6 V (table)
//   -> (v0.33e) x one fixed gain
//   -> S/H at t = n x st us (the Mirage's sample time [73], 30..99), linear between two analog samples
//   -> (v0.33d) the soft clip
//   -> code = floor(84.83 vbuf + 128), 1..255 (a 0 would end a wavesample on the DOC: stored as 1).
// Not modelled: the OS's threshold wait (the clip starts at once), the A/D's conversion delay.
struct IlImp {
    int hist[64];                 // the resampler's input: input i at hist[i & 31] and hist[(i & 31) + 32], Q14
    int fed, j;                   // inputs taken; the resampler's next output
    int km, ks;                   // jack scale: the filter's input argument a22 = (u x km) >> ks
    int jack_lp;                  // Q26
    IlCem cem; int gm, sh;        // the sampling filter
    int ac_lp, cin_lp, c70_lp;    // Q28, Q26, Q27
    int prev_vbuf;                // Q20
    int rel, step;                // the next S/H instant relative to the current analog sample, 8.24
    int path, jackc, spare;       // v0.33: IL_PATH_; the jack's high-pass (MIC / LINE); (v0.33e: the compensation removed)
    int irect, gain;              // v0.33 COMP: the rectifier's current, uA Q20; the gain IB / (2 I_rect), Q11
};
enum { IL_PATH_MIC = 0, IL_PATH_COMP = 1, IL_PATH_LINE = 2, IL_PATHS = 3, IL_KNOB_LEAST = 12, IL_KNOB_MOST = 18,   // v0.33f: the knob -12..+18
       IL_KNOB_STEPS = IL_KNOB_LEAST + IL_KNOB_MOST + 1 };
// (70 uA x 2^31) / d: the compressor's gain IB / (2 I_rect) in Q11 for I_rect = d (uA Q20); restoring division (iop7_import.h)
static inline int il_gain11(unsigned d) {
    unsigned r = 0, q = 0;
    for (int bit = 37; bit >= 0; --bit) {                 // the numerator 70 << 31: bits 37..31 are 70's, the rest 0
        r = (r << 1) | (bit >= 31 ? ((70u >> (bit - 31)) & 1u) : 0u);
        if (r >= d) { r -= d; if (bit < 31) q |= 1u << bit; }
    }
    return (int)q;
}
static inline int il_tab20(const int* t, int p, int sh) {      // linear read of a 1025-point table, p in Q(sh)
    if (p < 0) p = 0;
    if (p > (1024 << sh) - 1) p = (1024 << sh) - 1;
    const int i = p >> sh, fr = (p & ((1 << sh) - 1)) >> (sh - 15), a = t[i];
    return a + (((t[i + 1] - a) * fr) >> 15);
}
// path: IL_PATH_; level: the knob -12..+18 (0: LINE's analog clip, MIC / COMP at LINE 0's level); st: 30..99
static inline void il_imp_begin(IlImp* m, int path, int level, int st) {
    for (int i = 0; i < (int)(sizeof(IlImp) / 4); ++i) ((int*)m)[i] = 0;
    path = il_clamp(path, 0, IL_PATHS - 1); st = il_clamp(st, 30, 99);
    const int li = path * IL_KNOB_STEPS + il_clamp(level, -IL_KNOB_LEAST, IL_KNOB_MOST) + IL_KNOB_LEAST;
    m->km = IL_LEVEL_KM[li]; m->ks = IL_LEVEL_KS[li];
    m->path = path; m->jackc = path == IL_PATH_LINE ? IL_I_JACKL : IL_I_JACK;
    m->irect = IL_IMIN_Q20; m->gain = il_gain11((unsigned)IL_IMIN_Q20);
    m->gm = IL_I_GM[st - 30]; m->sh = 3 + IL_I_GE[st - 30];
    m->step = IL_I_STEP[st - 30];
}
#ifndef IL_IMP_DIV_HOOK
#define IL_IMP_DIV_HOOK ((void)0)                              // v0.33h: the asm's proof counts the divisions
#endif
static inline int il_imp_analog(IlImp* m, int u, unsigned char* out) {   // u: Q15 of the OP-1's full scale
    const int x26 = il_shl(((u >> 1) * m->km) >> (m->ks - 1), 4);            // Q22 -> Q26 (|a| <= 7.7); u >> 1: the resampler's
                                                                         // overshoot past full scale times km would wrap
    int d = x26 - m->jack_lp; m->jack_lp += ((d >> 11) * m->jackc) >> 11;
    if (m->path == IL_PATH_LINE) d = il_shl(il_tab20(IL_JACKCLAMP, (d >> 6) + (16 << 20), 15), 6);   // v0.33f: CR9 / CR10 at the node
    IlCem* c = &m->cem; const int uu = il_shl(il_tanh22(d >> 4), 4), sh = m->sh, gm = m->gm;
    c->s[0] += il_step(uu - c->t[0], gm, sh, 1 << (sh - 1));       c->t[0] = il_sat4(&c->s[0]);
    c->s[1] += il_step(c->t[0] - c->t[1], gm, sh, 1 << (sh - 1)); c->t[1] = il_sat4(&c->s[1]);
    c->s[2] += il_step(c->t[1] - c->t[2], gm, sh, 1 << (sh - 1)); c->t[2] = il_sat4(&c->s[2]);
    c->s[3] += il_step(c->t[2] - c->t[3], gm, sh, 1 << (sh - 1)); c->t[3] = il_sat4(&c->s[3]);
    d = il_shl(c->s[3], 2) - m->ac_lp; m->ac_lp += ((d >> 11) * IL_I_AC) >> 11;            // Q28 (s3 within +-4)
    const int vs20 = il_tab20(IL_SUMMER, (((d >> 14) * 14343) >> 3) + (16 << 24), 19);  // summer 1.75084 x, its swing; Q20
    int vbuf20;
    if (m->path == IL_PATH_LINE) vbuf20 = il_tab20(IL_SHIFT, ((((vs20 >> 6) * 3714) >> 2)) + (8 << 24), 18);   // LINE: R93 7.5k (x 6.8 / 7.5 into the 6.8k table)
    else {
        d = il_shl(vs20, 6) - m->cin_lp; m->cin_lp += ((d >> 11) * IL_I_CIN) >> 11;       // C80 into R3, Q26
        int vout20;
        if (m->path == IL_PATH_MIC) vout20 = il_tab20(IL_COMP_OUT, -(d >> 2) + (16 << 24), 19);   // unity gain: -cin, the cell, the swing
        else {                                                                          // COMP (iop7_import.h, v0.1): the op amp holds
            int cin15 = d >> 11;                                                        // the cell's current to the input's
            cin15 = il_clamp(cin15, -131071, 131071);
            vout20 = il_tab20(IL_COMP_OUT, -((cin15 * m->gain) >> 2) + (16 << 24), 19);  // Q15 x Q11 -> Q24; the cell, the swing
            const int target = (vout20 < 0 ? -vout20 : vout20) * 100 + IL_IMIN_Q20;    // |vout| / 10k + R72's current, uA Q20
            m->irect += ((target - m->irect) >> 12) * IL_I_RECT >> 10;                  // 33 ms
            const int e = 18350080 - (m->irect >> 13) * m->gain;                        // the gain for the next sample: one Newton
            if (e > 2000000 || e < -2000000) { IL_IMP_DIV_HOOK; m->gain = il_gain11((unsigned)m->irect); }  // step G (2 - I G / (70 x 2^31)); a jump
            else m->gain += (((m->gain * (e >> 4)) >> 13) * 936) >> 16;                // divided anew
        }
        d = il_shl(vout20, 7) - m->c70_lp; m->c70_lp += ((d >> 11) * IL_I_C70) >> 11;      // Q27
        vbuf20 = il_tab20(IL_SHIFT, (d >> 3) + (8 << 24), 18);
    }
    vbuf20 = ((vbuf20 >> 7) * IL_IMP_GAIN) >> 6;                                       // v0.33e: one fixed gain (Q13 x Q13 -> Q20)
    int n = 0;
    while (m->rel <= 0) {
        const int f = m->rel + (1 << 24);
        int v = m->prev_vbuf + ((((vbuf20 - m->prev_vbuf) >> 6) * (f >> 13)) >> 5);
        v = il_tab20(IL_SOFTCLIP, v + (16 << 20), 15);                               // v0.33d: the soft clip before the A/D
        out[n++] = (unsigned char)il_clamp((((v >> 8) * IL_CODE_SLOPE) >> 22) + 128, 1, 255);
        m->rel += m->step;
    }
    m->rel -= 1 << 24;
    m->prev_vbuf = vbuf20;
    return n;
}
// `count` clip samples (16 bits, `stride` apart) in, the codes out; answers how many (at most count x 0.76 + 2). The
// resampler's output j is the analog sample j - 27: il_imp_finish follows the last chunk.
// v0.33h: on the unit by hand in Blackfin assembly (il_imp_feed_m, illusions_imp_bfin.h, opt/imp33asm/gen_imp.py); this C
// everywhere else and as its reference (opt/imp33asm/run_fuzz_imp.sh: the same codes and the same state, bit for bit).
static inline int il_imp_feed_c(IlImp* m, const short* src, int stride, int count, unsigned char* out) {
    int n = 0;
    for (int i = 0; i < count; ++i, src += stride) {
        const int q = *src >> 1;
        m->hist[m->fed & 31] = q; m->hist[(m->fed & 31) + 32] = q; ++m->fed;
        while ((3 * m->j) >> 3 < m->fed) {
            const int base = (3 * m->j) >> 3; const short* h = IL_POLY[(3 * m->j) & 7];
            const int* x = m->hist + (base & 31) + 32;
            int acc = 0;
            for (int t = 0; t < 21; ++t) acc += h[t] * x[-t];
            if (m->j >= IL_POLY_DELAY) n += il_imp_analog(m, acc >> 14, out + n);
            ++m->j;
        }
    }
    return n;
}
#if defined(__bfin__) && defined(IL_ASM)
// what il_imp_feed_m reads: the call, the tables and the constants (the asm has none of its own)
struct IlImpArgs {
    IlImp* m; const short* src; int stride, count; unsigned char* out;
    const short* poly; const short* tanh; const short* corr4;                       // tanh: IL_TANH + 512 (its centre)
    const int *jackclamp, *summer, *shift, *comp_out, *softclip;
    int ac, cin, c70, rect, imp_gain, slope, imin, delay;
};
extern "C" int il_imp_feed_m(const IlImpArgs* a);                                     // illusions_imp_bfin.h
static_assert(__builtin_offsetof(IlImp, fed) == 256 && __builtin_offsetof(IlImp, j) == 260 && __builtin_offsetof(IlImp, km) == 264
              && __builtin_offsetof(IlImp, ks) == 268 && __builtin_offsetof(IlImp, jack_lp) == 272 && __builtin_offsetof(IlImp, cem) == 276
              && __builtin_offsetof(IlImp, gm) == 308 && __builtin_offsetof(IlImp, sh) == 312 && __builtin_offsetof(IlImp, ac_lp) == 316
              && __builtin_offsetof(IlImp, cin_lp) == 320 && __builtin_offsetof(IlImp, c70_lp) == 324 && __builtin_offsetof(IlImp, prev_vbuf) == 328
              && __builtin_offsetof(IlImp, rel) == 332 && __builtin_offsetof(IlImp, step) == 336 && __builtin_offsetof(IlImp, path) == 340
              && __builtin_offsetof(IlImp, jackc) == 344 && __builtin_offsetof(IlImp, irect) == 352 && __builtin_offsetof(IlImp, gain) == 356,
              "illusions_imp_bfin.h reads IlImp at these offsets");
static_assert(__builtin_offsetof(IlImpArgs, poly) == 20 && __builtin_offsetof(IlImpArgs, softclip) == 48 && __builtin_offsetof(IlImpArgs, ac) == 52
              && __builtin_offsetof(IlImpArgs, delay) == 80 && IL_PATH_MIC == 0 && IL_PATH_LINE == 2,
              "illusions_imp_bfin.h reads IlImpArgs at these offsets");
static inline int il_imp_feed(IlImp* m, const short* src, int stride, int count, unsigned char* out) {
    const IlImpArgs a = { m, src, stride, count, out, &IL_POLY[0][0], IL_TANH + 512, IL_CORR4, IL_JACKCLAMP, IL_SUMMER, IL_SHIFT,
                          IL_COMP_OUT, IL_SOFTCLIP, IL_I_AC, IL_I_CIN, IL_I_C70, IL_I_RECT, IL_IMP_GAIN, IL_CODE_SLOPE, IL_IMIN_Q20, IL_POLY_DELAY };
    return il_imp_feed_m(&a);
}
#else
static inline int il_imp_feed(IlImp* m, const short* src, int stride, int count, unsigned char* out) { return il_imp_feed_c(m, src, stride, count, out); }
#endif
static inline int il_imp_finish(IlImp* m, unsigned char* out) {
    const short zero = 0; int n = 0;
    for (int j = 0; j < 12; ++j) n += il_imp_feed(m, &zero, 0, 1, out + n);
    return n;
}
