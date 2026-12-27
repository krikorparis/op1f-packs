# The render's sample loop by hand in Blackfin assembly (illusions v0.8, 2026-12-17)

Krikor's item 2 + 11 of CPU_OPTIONS.md: the per-sample loop of il_run in hand-written Blackfin code, no change to the
sound, proved to the bit against the C in the GNU Blackfin simulator.

## What changed in the render (pack/illusions/illusions_dsp.h, v0.8)
A mono block without a fade (every block but the one a Drop's fade runs in) now runs in two passes:
1. **The DOC and the voice line**, a DOC frame (3 samples, one Mirage sample step) a turn, with no frame test per
   sample (item 11): both oscillators, the levels, the RC node and its three bins, written into the odd words of `out`.
   The frame a block cuts (its first and last 1-2 samples) stays in C.
2. **The filter G, the coupling C182 and the output**, a sample a turn: the input clamp, the feedback, the input tanh
   (table + interpolation), the four stages (step, truncation, saturation table, clamp at +-2), C182, the output.

On the unit both passes are assembly (`illusions_filt_bfin.h`, a top-level asm included by illusions.cpp only):
| routine | does | C reference (illusions_dsp.h) |
|---|---|---|
| `il_filt_m` | pass 2, any held gain (32767, or 0 while a Drop holds the sound silent) | `il_filt_c` |
| `il_line_m` | pass 1, both layers FWD or TRIG, no boost (PLAIN): 4 loops, one per pair of loop flags | `il_line_c` |
| `il_line_x` | pass 1 with the PLAY MODEs (BWD, ping-pong), no boost | `il_line_x_c` (il_osc<1>, il_move, il_node) |
| `il_line_b` | pass 1 with a VOLUME boost (il_lvl's soft knee; values past 16 bits: node by 32-bit multiplies) | `il_line_x_c` |
Not changed: the block a fade runs in (FADE, C as v0.7), the stereo chain (unused since v0.5, C as v0.7).

The working memory of the asm (its 22 words, the line's argument block) is static, not on the stack: the render's
stack frame is v0.7's (268 bytes); the routines add their 28 bytes of saved registers.

## Files
- `gen_filt.py`: writes the assembly. `python3 gen_filt.py out.s ../../pack/illusions/illusions_filt_bfin.h` (the .s
  for the tests, the .h for the pack: the same text). Reads IL_NODE_B / IL_NODE_E / IL_C_AC from illusions_tables.h;
  the struct offsets it uses are checked by static_asserts in illusions_dsp.h (Blackfin build only).
- `run_be8.sh [BLOCKS]`: v0.8 against v0.7 (`pack/illusions/_v7_backup`), every sample and the voice state, over
  `bitexact8.cpp`'s 216 cases: on the computer (C against C) and in the simulator (asm against v0.7's C). Also checks
  that the pack's illusions_filt_bfin.h is gen_filt.py's output. BLOCKS 700: the full proof (~20 min).
- `run_fuzz8.sh`: `fuzz8.cpp`, each routine against its C on random states and inputs (filter stages past the clamp,
  inputs past the clamps, oscillators past the end, off, empty layers, loops of one frame, big steps, ping-pong edges,
  boosts up to +24 dB).
- `bench8.sh <dir> [asm]` + `bench8.cpp`: the simulator's CYCLES a mono render.
- `micro_timing.s`, `micro_timing2.s` (+ `.names`): the simulator's cycles for 50 of one instruction or pair each (`bfin-elf-as`, `bfin-elf-ld -e start -Ttext 0x1000`, `run --environment operating`: one DBG line each, in the order of the .names file).
- `../build_bfin_toolchain.sh`: the compiler, binutils and (v0.8) the simulator.

## Proof (2026-12-17)
- `run_be8.sh 700`, simulator: **216 cases, 64,512,000 samples, 0 differ, 0 voice states differ** (107 voices put
  to rest on the way). The cases: bitexact.cpp's 72 (mono / stereo / square / two layers at 99 us, RESO 0/20/40, MIX
  0/50/100, loop on/off), each with a fade out and a held silence (a Drop), a retrigger and a pitch x3; the same 72 with
  the v0.4 controls (PLAY MODEs fwd / bwd / pp fwd / pp bwd / trig, VOLUME -inf / -6 / 0 / +12 / +24 / +6 dB, random
  TUNE, start and end set); 72 with short samples without a loop (rests), an empty layer, and a second note after the
  rest. Paths taken: il_line_m 98,533 calls, il_line_x 9,645, il_line_b 13,938, il_filt_m 117,265 at full gain and
  4,851 held silent. The musical cases never take a stage past +-2: `fuzz8.cpp` covers the clamp.
- Computer: the same 216 cases, C against C: 0 differ. Glue test 62/62 (also with the overflow sanitizer),
  dsp_test_v4 passes, x86 -m32 -Werror clean, the Blackfin build -Werror clean, only op1f_* wanted, no division.

## Measured (simulator CYCLES a mono render, average / peak of 32 blocks, two layers, MIX 50)
| case | v0.7 | v0.8 |
|---|---|---|
| fwd, RESO 0 | 51,055 / 51,189 | 17,651 / 17,786 |
| fwd, RESO 40 | 52,489 / 52,623 | 17,679 / 17,814 |
| pp fwd, RESO 40 | 56,946 / 57,117 | 20,771 / 20,949 |
| held silent (a Drop) | 51,849 / 51,983 | 18,195 / 18,330 |
| VOLUME +12 dB | 56,607 / 57,137 | 25,224 / 25,754 |
| VOLUME +24 dB, pp fwd | 60,418 / 60,800 | 26,981 / 27,321 |
Where a v0.8 render goes (fwd, RESO 40): filter 13.6k (106 cycles a sample), line 2.9k (68 a DOC frame), the rest of
render (pitch, coefficients, the cut frames, the rest test) about 1.1k.

(Correction, 2026-12-26: it does not. It counts none of the waits between instructions, and ADI gives 1 cycle for a 32-bit multiply on the unit's
Blackfin+ core, not 3: docs/ASM_CHECK_v049_2026-12-26.md. Since v0.50 the assembly is written by gen_filt50.py; gen_filt.py is v0.8 to v0.49's.)
The simulator counts the pipeline's stalls as the Blackfin has them (`micro_timing.s`): a 32-bit multiply 3 cycles,
a taken conditional branch 8 (4 when hinted), a jump 5, loads and parallel issue free; it does not count the
pointer-register stalls, memory waits or interrupts (the unit's base counts interrupts in a render, and USB audio
adds 15,000-30,000 to a logged peak, level-9.md). So these are not the unit's numbers: the recipe's "cycles" stays
40,000 until the unit's log gives v0.8's peak (then: peak + ~11 %, rounded up to a thousand, as level-9.md says).

## How the code was made faster than the compiler's
- The compiler ran out of the 8 data registers (~25 live values) and rebuilt 32-bit constants. Here: the states and
  the block's constants are read through circular I registers in the parallel slots of other instructions (free), the
  table index is (s + 2^27 + 2^15) >>> 16 (one add, one shift; the same value as ((s >> 15) + 1) >> 1 + 2048), the
  clamp tested on that index by one unsigned compare of pointer registers, the tanh interpolation a 16 x 16 multiply.
- The 32-bit multiplies that must stay (the four stage steps, the input level, the feedback, C182: 3 cycles each) are
  about a quarter of the filter's time. The rest is the stage chain (each stage needs the one before).
- The line: the common path falls through (no taken branch), a loop for each pair of loop flags, the levels and the
  node on the dual 16 x 16 MACs (every value within 16 bits when no layer is boosted).

## v0.10 (2026-12-17): the loop's crossfade
- `IlLayer.fade` (% of the loop) -> `il_xf_of` (length, 2^23 / length kept in the voice's spare words) -> the zone
  `[xb, xb + xn)`. In C `il_xfade` (il_osc) and `il_osc_c`; in the assembly a zone test after each oscillator's byte
  (one unsigned compare), the mix out of line: `code = a + ((b - a) w >> 15)`, b a loop earlier (fwd) or later (bwd).
- `il_line_m` has 9 loops: for each oscillator no loop / a loop / a loop with its crossfade (`IlLineArgs.sel`, set by C).
  `il_line_x` and `il_line_b` test the zone in their generic oscillator (fwd and bwd; ping-pong has none).
- Proofs: `run_be8.sh 700` (fade 0 = v0.7 to the bit), `run_fuzz8.sh` (random fades: 1,407 line trials with a crossfade,
  0 differ), `run_xf_render.sh` (whole renders with fades, v0.10's C against its assembly: 144 cases, 13,271,040
  samples, 0 differ, states equal), `fadecheck.cpp` (computer: a sine looped off its period, the jump at the loop point
  56 codes at 0 %, 4 at 50 / 100 %, fwd and bwd).
- Simulator cycles a mono render (average / peak): fwd 17,937 / 18,075 (v0.8 17,651: the crossfade's setup a block),
  fwdbwd 21,464 / 21,649, +24 dB 27,672 / 28,026; a 300-frame loop always in a 100 % crossfade: fwd 18,619 / 18,762,
  bwd 24,126 / 24,357.

## v0.13 (2026-12-17): oscillator 2 as the Mirage's (the sound changes, Krikor's request)
- The voice line's oscillator 2 strobed at tick 4 (2 us after oscillator 1: DOC slots 4v and 4v + 2), was 34: new
  IL_NODE_B / IL_NODE_E (gen_tables.py), which gen_filt.py writes into the routines. IL_NODE_B[2] (oscillator 2 in the
  first bin) is no longer 0: in il_line_b (values past 16 bits) that row's sum could pass 32 bits with both layers in
  the soft knee, so it is summed by halves, exactly: ((x >> 1) + (y >> 1) + (x & y & 1)) >> 14 with x = s B0 + a B1,
  y = b B2 (node32_row; il_node's C the same). il_line_m / il_line_x: the 40-bit MACs, no change but the constants.
- OSC2 DETUNE ([33] on the frequency word) and oscillator 2's start 4-5 DOC frames late are in il_render (C on the
  unit too): the step and the block's split; no change to the routines.
- `run_be13.sh [BLOCKS]`: run_be8.sh's proof with v0.13's own C as the reference (run_be8.sh compared with v0.7, whose
  sound v0.13 no longer has); OSC2 DETUNE drawn over 0..99.
- Proofs: run_be13.sh 700: 216 cases, 64,512,000 samples, 0 differ, 0 voice states differ (108 rests), run_fuzz8.sh 246 filter trials / 1,407 line trials, 0
  failures; run_xf_render.sh 144 cases, 13,271,040 samples, 0 differ.
- Cycles a mono render (bench8.sh, simulator, average / peak): fwd RESO 0 17,829 / 17,933; RESO 40 17,854 / 17,958; pp
  fwd 21,360 / 21,511; held silent 18,370 / 18,474; +12 dB 27,017 / 27,445; +24 dB pp fwd 28,798 / 29,151; crossfade
  fwd 18,514 / 18,626, bwd 24,034 / 24,241. The boosts about +1.1k (the exact sum), the rest as v0.10.

## v0.18 (2026-12-18): oscillator 2 modulating oscillator 1 (il_line_mod), and il_line_bf
- `il_line_mod`: il_frame_mod (illusions_dsp.h) a DOC frame, 16 loops chosen by C (`IlLineArgs.mtype` = type + 4 fast +
  8 boost, `il_mod_args`): ring / fm / am / sync x fast oscillators (both layers FWD / TRIG, no crossfade: il_line_m's,
  loop or end in the rare path) or general ones (il_line_x's) x levels without boost (16 x 16, node on the MACs) or with
  (il_lvl's knee, 32-bit node). AM on the 16 x 16 multipliers (exact for an amount of 1..100), FM's inc0 >> 10 once a
  block, SYNC's wrap test in oscillator 2's wrap path (fast) or without branches (general). The frame a block cuts also
  goes through il_line_mod (one frame). Fade block and stereo stay C.
- `il_line_bf`: il_line_b's work (a boost) with both layers FWD / TRIG and no crossfade, on the fast oscillator: no
  change to the sound, 235.0 -> 176.6 cycles a DOC frame.
- Proofs: `run_fuzz18.sh` (24,000 trials, 0 differ; mutation checks caught), `run_mod_render.sh` (1,024 cases,
  24,207,360 samples, 0 differ, states equal), `run_fuzz8.sh` (+ il_line_bf: 0 failures), `run_be13.sh 700` (216 cases,
  64,512,000 samples, 0 differ). Cycles: `run_micro18.sh` (a DOC frame), `bench18.cpp` (a render; built as bench17 was).
- Render (simulator, RESO 40): both layers 0 dB: off 18,872, ring 19,247, fm 19,478, am 19,411, sync 19,362; layer 2
  +3 dB: off 23,478 (v0.17 25,932), ring 23,853, fm 24,085, am 24,018, sync 23,969. Text 175,916 B (v0.17 162,896).
