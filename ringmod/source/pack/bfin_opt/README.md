# v0.15 (2026-12-20): RANGE NOTE

- `bitexact_v13.cpp`: RANGE 0..3 with random notes and ratios (`new_note_inc` in tu_new.cpp), 11 value words;
  `-DV14_ONLY` keeps v0.14's ranges. `run_sim_v15old.sh` / `run_host_v15old.sh` (OLD=<v0.14c source>): v0.15 against
  v0.14c's C at every v0.14 setting. `bench13`: two NOTE cases. Results: ../README.md, "v0.15".

# v0.14 (2026-12-20): the square carrier, SYNC and the grid taken out; frame_bench/

`bitexact13.cpp`, `bitexact_v13.cpp`, `bench13.cpp/.sh` follow v0.14's values (RmClock without SYNC's words, RANGE
0..2, PHASE 0..1, carrier wave 0..1). The proofs' results are in ../README.md, "v0.14". `frame_bench/`: the frame
function in the simulator with the base's painting modelled in C (`run.sh DIR [SHIFT]` on any version's
ringmod.cpp): our cycles, the helpers' cycles, calls and pixels by kind, op1f_more_get / heard a frame.

# v0.13 (2026-12-20): the new loops, and the proofs

- **`gen_rm.py` adds:**
  - the carrier pass's mode 3: the unit's signal as the carrier, mode 2's loop on two planar arrays, the right read
    through I1;
  - `rm_take_bfin`: the live input in the signal's place, or added with `R = R + R (S)`, 32-bit saturation.
  - The carrier pass now takes its pair table from the caller (`car2`: `RM_CARRIER2`, `RM_CTRI2` or `RM_CSQR2`).
- **`run_sim13.sh [BLOCKS CASES FUZZ]`:** v0.13 with the assembly against v0.12's C (`ref_v012/`), at v0.12's
  settings, every sample and the state up to the carrier arrays. `400 48 10000`: 2,431,108 samples, 633,600 state
  words, 10,000 fuzz runs, 0 differ. `run_host13.sh 600 48 100000` (C against C): 3,647,046 samples, 0 differ.
- **`run_sim_v13.sh [BLOCKS CASES]`:** the new features, v0.13 with the assembly against v0.13's C built for the
  Blackfin (`tu_c13.cpp`). It covers every SOURCE, wave, RANGE, PHASE RST, SYNC division and group, the tape starting
  and stopping, DRIVE, OFFSET, MIX and frames 1..64. `400 64`: 3,237,058 samples, 4,428,800 state words, 0 differ.
  The assembly's own counts (rails, rail_n, hot) are left out: only the cost depends on them.
- **`bench13.sh`:** 18 cases. The worst is INPUT AS CARRIER at DRIVE 100, loud: 20,574 at most. SIGNAL AS CARRIER at
  DRIVE 100: 19,454.

# The sound by hand in Blackfin assembly (The Ring v0.12, 2026-12-17)

Krikor: "optimize the code for Blackfin and be sure to have the lower cost on the machine CPU", with v0.11's sound
kept ("it sounds good"). v0.12 changes no sample: every output sample and every state word is v0.11's, proved in the
GNU Blackfin simulator (below).

## What runs in assembly (`../gen_rm.py` writes `../ringmod_chan_bfin.h`)
| routine | does | C reference (`../ringmod_dsp.h`) |
|---|---|---|
| `rm_chan_bfin` | the channel pass, a sample a turn: input high-pass, DRIVE and the rails, LEVEL's peak, wet high-pass, both OTA tanh, the ring, MIX, the take-back, DC blocker, soft clipper. Six loops: INT / EXT carrier x rails out of line (counted) / inline ("hot"), and INT with the right side written too (the mono shortcut) | `rm_channel_c` |
| `rm_car_bfin` | the carrier pass: internal carrier (one side, or both with OFFSET), or the live input's tanh | `rm_carrier_c` |
| `rm_udiv_bfin` | the clock lock's division (shift and subtract, ROT through CC) | `rm_udiv_c` |

`ringmod.cpp` defines `RM_ASM` before including `ringmod_dsp.h`, which then includes `ringmod_chan_bfin.h` (a
top-level asm, so once, in ringmod.cpp). On the computer (tests, previews) the C runs. The C picks the assembly only
where it is exact: the channel pass packs f and 32768 - f in one word, so a MIX ramp whose f leaves 1..32767 (a ramp
ending at MIX 0..5) runs `rm_channel_c` for that block.

How the assembly saves cycles, with the same arithmetic:
- `rm_mulq15(x, c)` (3 filters) = `x + ((2^14 - x k) >> 15)`, k = 32768 - c: one 32-bit multiply in place of the
  split; exact while `x k` fits 32 bits (|x| < 2^24; the filters stay under 2^21).
- the tanh tables as pairs (`RM_TANH2`, `RM_CARRIER2` in `../ringmod_tables.h`: d = t1 - t0 high, t0 low): one load
  a lookup; the two OTA lookups interleaved.
- `ring x f` and `td x (32768 - f)` in one dual 16 x 16 multiply (INT carrier); f and 32768 - f ramp in one vector add.
- `tu = RM_AUDIO_LEAK - carrier` made once in the carrier pass for both sides (v0.11 subtracted it in each side's loop).
- the block's constants read in turn through I0 (circular, `RM_KSTREAM`) in the parallel slots of other instructions.
- the rails: out of line while few samples reach them (counted); once at least 7/16 of a block's samples went past
  them, the next block takes the "hot" loop, with the rails inline and no branch (+23 cycles a sample against +46 each
  out of line). Only the cost changes.
- the mono shortcut's right side written by the same loop (+1 cycle a sample, in place of v0.11's copy loop).

## Files
- `run_sim.sh [BLOCKS CASES FUZZ]`: the proof. `bitexact.cpp`: 48 random sessions (knobs, MIX down to 0, DRIVE, OFFSET,
  RANGE, WAVE, the clock lock and its notes, EXT with full-scale input, silence / saws / full-scale squares and noise,
  frames 1..64, held mono for the shortcut), v0.11's C (`ref_v011/`) against v0.12 with the assembly, every sample and
  state word; then the fuzz: the channel pass alone, assembly against `rm_channel_c`, on random states, ramps, inputs,
  cool and hot loops, with and without the right side.
- `run_host.sh`: the same on the computer, v0.12's C against v0.11's C.
- `bench.sh [v011]`: the simulator's cycles a stereo block (8 cases). `chan_udiv.sh`: the channel routine alone, and
  60,000 random divisions against the C.
- `build_bfin_toolchain.sh`: builds open-xy's Blackfin compiler and the GNU Blackfin simulator on Linux (the illusions
  pack's script; ~10 min in the cloud workspace). For analysis only: the pack is built by `../../Build ringmod pack.command`.
- `common.sh` (paths: BFIN, NEW, REF), `start.s`, `divs.c` (division helpers for the test programs only).

## Proof (2026-12-17, simulator, `run_sim.sh 400 48 10000`)
2,432,406 samples, 0 differ; 633,600 state words, 0 differ; 2,955 blocks in the hot loop and 1,144 in the mono
shortcut; 10,000 fuzz runs (1,567 through the C fallback), 0 differ. On the computer (`run_host.sh 600 48 100000`):
3,649,380 samples, 0 differ. The rails and the soft clipper were taken by about 35 % and 28 % of the channel samples
of these sessions. `rm_udiv_bfin`: 60,000 random divisions, 0 differ.

## Measured (simulator cycles a 64-frame block, average / peak; `bench.sh`)
| case | v0.11 (C) | v0.12 |
|---|---|---|
| mono, DRIVE 0 | 17,049 | 8,108 |
| mono, DRIVE 100, loud | 18,655 / 19,801 | 9,688 / 10,796 |
| stereo, DRIVE 0 | 30,511 | 14,428 |
| stereo, DRIVE 100, loud | 33,201 / 35,871 | 17,199 / 18,838 |
| stereo + OFFSET | 31,395 | 15,267 |
| EXT, DRIVE 0 | 31,881 | 16,041 |
| EXT, DRIVE 100, loud | 34,588 / 37,241 | 18,832 / 20,451 |
| stereo, LFO locked | 31,847 | 14,828 |

The channel pass: ~94 cycles a sample (v0.11's compiled C: ~210). The division: 414 cycles (C 1,794).
The simulator counts the pipeline (a 32-bit multiply 3 cycles, a taken branch 8 / 4), not memory waits,
address-register stalls or interrupts: these are not the unit's numbers. The unit logged v0.11 at 19.6k cycles on
average and 28.5k at most (7 periods in the illusions logs of 2026-12-17). The recipe keeps 70,000 declared until the
unit's log gives v0.12's peak.
