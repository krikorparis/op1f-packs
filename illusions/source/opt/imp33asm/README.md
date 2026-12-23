# opt/imp33asm: the import's chain in Blackfin assembly (v0.33h, 2026-12-23)
- gen_imp.py <folder>/illusions_imp_bfin.h: writes il_imp_feed_m (reads illusions_tables.h beside its output). One loop per path
  (MIC / COMP / LINE), the resampler's 21 taps on the MAC, states and constants in three 16-word blocks on the stack (SP, FP,
  P5) so most loads issue in parallel. The A/D's 1..255 clamp is left out because the soft clip's table keeps the codes in
  1..253 (the generator checks this from the tables and puts the clamp back if that ever changes).
- run_fuzz_imp.sh [folder] [seeds]: fuzz_imp.cpp in the simulator, asm against il_imp_feed_c: random clips (noise, full-scale
  squares, saws, silence, bursts), the three paths, DRIVE -12..+18, st 30..99, random chunks, strides 1 / 2, il_imp_finish; same
  codes, count and IlImp to the bit. The COMP's division never happens with real clips (33 ms rectifier), so a third of the
  COMP cases start from a state far off to run it. 2026-12-23: seeds 1-10, 600 cases, 0 differ, 68 divisions (run on pack/illusions).
- mutants_imp.sh: 5 one-instruction changes; the fuzz finds each (2026-12-23: 5 of 5).
- Bench: ../import33/bench_import.cpp built with -DIL_ASM -include illusions_imp_bfin.h (cycles a clip sample, busiest 2048-sample
  frame): MIC 1,604 -> 789 (3.29 M -> 1.62 M), COMP 1,761 -> 925 (3.61 M -> 1.90 M), LINE 1,583 -> 749 (3.24 M -> 1.54 M).
