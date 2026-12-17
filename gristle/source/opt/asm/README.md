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
