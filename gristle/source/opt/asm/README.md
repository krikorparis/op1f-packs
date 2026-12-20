# The Gristleizer's frames by hand in Blackfin assembly (v0.1.5, 2026-12-17)

Krikor: the whole code in the OP-1's own form, optimized, the sound unchanged to the bit.

## What runs in assembly, what stays C, and why
| part | where | why |
|---|---|---|
| each frame, left and right: DRIVE's level, C1/R1, IC2A x11 and its rails, node X (VCA) or the band-pass and the FET (VCF), IC2B, the DC blocker, the take-back, the peak, MIX, the output clipper | `gz_frames_vca` / `gz_frames_vcf` (assembly) | 92 % of v0.1.4's cycles (`../README.md`) |
| the LFO's step every 4 frames (free or locked) and Q2, C7, the control network | `.Lgz_lfo` (assembly) | 7-8 % of v0.1.4's cycles |
| the block's setup: the clock (gz_lock_block, gz_udiv), the take-back and its smoothing, the table positions | C (`gz_block_clock`) | about 100 cycles a call; the clock's divisions only when the tempo or division change, a remainder a block with BARS |
| BIAS clean (`gz_bias_clean`) | C | once per click, on the display thread |
| the card, the knobs, the clicks, the page | C (`gristle.cpp`) | the display thread; the page's time is the base's paint helpers' (the page holds its picture instead: `../page/`) |

The C of every routine stays in `gristle_dsp.h` (`gz_frames_c`, `gz_lfo_step`, `gz_lock_step`, `gz_lfo_after`,
`gz_audio`): the computer's tests run it, and it is what the assembly is proved against.

## v0.1.6 (2026-12-20): the sound changed on purpose, the assembly regenerated and proved against the new C
- Changed in the assembly: each channel of each frame keeps the dry's peak (`GzLoop.pkd`, offset 132: three
  instructions, the loads in parallel slots) for the level cap; new routine `gz_take_bfin` (The Ring's rm_take_bfin,
  v0.13: the live input in the place's sound's place, or added with (S)aturation), not packed. Everything else that
  v0.1.6 changed (WIDE's tables, DRIVE's range, the cap's followers) is the block's C setup and the tables.
- Proofs (simulator, the shipped `gristle_bfin.h`'s text): `run_be.sh 2000 24 0`: 48,000 blocks, 2,910,144 frames;
  `run_be.sh 2000 24 2000`: 48,000 blocks, 2,916,478 frames: 0 samples, 0 states differ (WIDE in a quarter of the
  cases and switched on the way; the cap's state is in GzState, so compared too). `run_fuzz.sh 30000`: 0 differ, and
  30,000 gz_take_bfin trials against gz_take_input_c (both modes, 1..64 frames, full-scale saturation): 0 differ.
  Planted faults 1..19 (1,500 trials each): every one caught (17: the dry's peak, 18: the sum unsaturated, 19: the
  copy's right channel).
- Found on the way: fuzz.cpp took its random choices from the generator's low bits (an LCG: their period is 2^bits),
  so a change in the number of draws could pin `wave` to one value. Now the high bits. (And the v0.1.6 edit had first
  put `a.wave` behind a comment: faults 14 and 15 then went uncaught, which is how it showed.)
- Cycles a call (simulator, `../sim/run_bench_asm.sh`, average / most of 32 blocks), v0.1.5 -> v0.1.6:
  | case | v0.1.5 | v0.1.6 |
  |---|---|---|
  | 0 VCA free, DEPTH 100, BIAS 62, DRIVE 1000 | 28,915 / 33,236 | 27,547 / 29,939 |
  | 1 the same, locked 1/16 | 29,177 / 29,838 | 27,982 / 29,951 |
  | 2 the same, locked BARS | 30,115 / 34,394 | 28,818 / 33,717 |
  | 3 VCF free | 37,074 / 40,380 | 35,654 / 39,144 |
  | 4 VCF locked | 36,852 / 37,479 | 35,600 / 37,567 |
  | 5 VCF locked BARS | 38,863 / 48,129 | 37,350 / 47,194 |
  | 6 VCA, the start values | 24,840 / 24,840 | 25,581 / 25,582 |
  | 7 VCF, the start values | 32,656 / 32,656 | 33,403 / 33,404 |
  | 8 VCA start values, MIX 50 | 27,785 / 27,785 | 28,530 / 28,531 |
  | 9 VCA square, BIAS 1000 | 31,618 / 33,288 | 30,168 / 32,943 |
  | 10 VCF rising ramp, BIAS 300, DRIVE 1000 | 36,349 / 37,007 | 35,151 / 37,113 |
  | 11 VCF SPEED 8000, BIAS 900, MIX 70 | 40,065 / 46,989 | 38,174 / 44,109 |
  | 12 (new) VCA start values, WIDE, SPEED 8000 (99 Hz) | - | 25,601 / 26,234 |
  | 13 (new) VCA start values, INPUT + SIGNAL | - | 26,152 / 26,153 |
  | 14 (new) VCA start values, INPUT | - | 25,906 / 25,907 |
  The dry's peak and the cap: +741 a call at the same settings (case 6, 3 %). DRIVE 1000 is now +12 dB, not +24: the
  hot cases take the op amps' knees less often, so they cost less than v0.1.5's at the same numbers.

## v0.1.7 (2026-12-20): the assembly unchanged
PHASE RST keeps only FREE and NOTES; the reset is the block's C setup (gz_lock_block), so gristle_bfin.h is not
regenerated. bitexact.cpp and ../sim/bench_gz.cpp no longer set GzClock's tape_ok / tape_place (gone); the bench's
cases 2 and 5 ("locked BARS", phase 2) now play FREE. Not rerun in the simulator in this session (no toolchain built):
the C setup's change is proved on the computer by ../../test/phase_cut_check.cpp.

## Files
- `gen_bfin.py`: writes the assembly. `python3 gen_bfin.py out.s ../../pack/gristle/gristle_bfin.h` (the .s for the
  tests, the .h for the pack: the same text). `--nopack` leaves the parallel slots out; `--fault=N` (tests only)
  changes one instruction in one path.
- `run_be.sh <dir> [CASES] [BLOCKS] [FIRST]` + `bitexact.cpp`: gz_block_clock with the assembly against the same header's
  C, every output sample and the whole GzState after every block. On the computer (`g++ -DREF_H=... -DNEW_H=...`) the
  same file compares two headers' C (v0.1.5's refactor and clean-up against v0.1.4).
- `run_fuzz.sh <dir> [TRIALS] [--fault=N]` + `fuzz.cpp`: each routine against gz_frames_c from random states.
- `check_loops.py`: every hardware loop's end after its start, within 2046 bytes (the assembler wraps a too-far end
  without an error: found and checked on every build since).
- `micro/`: the multiplies' forms checked one by one in the simulator (`m.s`/`t.cpp`: single forms; `m2.s`/`t2.cpp`:
  the dual (M)/(FU) form; `ms.s`/`ts.cpp`: gz_mulq15 unsigned and signed against the C, 200,000 values each, edges
  included).
- The simulator and compiler: `../../../Illusions_OP1/opt/build_bfin_toolchain.sh`, then `../sim/sim_cyclog.sh`.

## Proof (2026-12-17, the shipped files)
- `run_be.sh 2000 24 0`: 48,000 blocks, 2,912,750 stereo frames; `run_be.sh 2000 24 2000`: 48,000 blocks, 2,918,369
  frames. In all 4,000 cases, 96,000 blocks, 5,831,119 frames: 0 samples, 0 states differ.
- `run_fuzz.sh 30000`: 0 differ. Planted faults 1..16 (`--fault=N`, 1,500 trials each): every one caught.
- Computer: v0.1.5's C against v0.1.4's, 3,000 cases (4,371,667 frames): 0 differ.
- Found by the fuzz on the way (and fixed before these runs): MIX's ramp ((to - mix) >> 6 rounds down) can end up to
  63 under 0 in a block's last frames, so gz_mulq15(y, mix) takes a negative factor; the assembly's unsigned form gave
  the wrong product there. Now mulq15s (signed). The musical cases had not reached it.

## How it was made faster than the compiler's
- gz_mulq15 as one dual multiply (MAC1 x.H r signed x unsigned, MAC0 x.L r unsigned) and three ALU steps, exact for
  any 32-bit x (the compiler: two 32-bit multiplies, 3 cycles each, and the splitting). gz_mul30: three multiply
  instructions instead of four.
- The constants and states are read in the free parallel slots of earlier instructions (the packer in gen_bfin.py:
  a load moves up past instructions that neither name its register nor write its address; the hot constants within a
  parallel load's 60-byte reach: GZ_ASM_K's first 16 words and each mode's own copied to the routine's stack).
- gz_ratio's three column scales folded into one (no `base` additions) and its 0 .. 18 V clamp left out: its input is
  IC2A's gz_sat output, within -7.3 .. +8 V, so the clamp cannot act.
- The rare paths (the knees, MIX below 100, the FET pinched off / its soft edge / saturation) out of line, the common
  path falling through.

## Cycles (simulator, a call of 64 stereo frames, average / most of 32 blocks; `../sim/run_bench.sh`, `run_bench_asm.sh`)
| case | v0.1.4 C | v0.1.5 |
|---|---|---|
| VCA free, DEPTH 100, BIAS 62, DRIVE 1000 | 63,203 / 64,889 | 28,915 / 33,236 |
| the same, locked 1/16 | 63,655 / 65,204 | 29,177 / 29,838 |
| the same, locked BARS | 64,021 / 66,009 | 30,115 / 34,394 |
| VCF free | 77,525 / 80,738 | 37,074 / 40,380 |
| VCF locked | 78,698 / 81,534 | 36,852 / 37,479 |
| VCF locked BARS | 78,536 / 81,664 | 38,863 / 48,129 |
| VCA, the pack's start values | 68,776 / 70,160 | 24,840 / 24,840 |
| VCF, the start values | 78,851 / 80,934 | 32,656 / 32,656 |
| VCA start values, MIX 50 | 70,568 / 71,952 | 27,785 / 27,785 |
| VCA square, BIAS 1000 (the low rows) | 64,522 / 67,342 | 31,618 / 33,288 |
| VCF rising ramp, BIAS 300, DRIVE 1000 | 77,984 / 80,599 | 36,349 / 37,007 |
| VCF SPEED 8000, BIAS 900, MIX 70 | 77,603 / 82,711 | 40,065 / 46,989 |
Where a VCA call goes now (start values, 24,840): per sample and channel ~34 input + high-pass + IC2A, ~68 node X,
~33 DC blocker + take-back, ~13 clipper and store; per frame ~32 (the two channel calls); the LFO ~3,500 a call.
Left as it is: both channels written out in the loop (saves ~1,300) do not fit a hardware loop's 2046 bytes.

