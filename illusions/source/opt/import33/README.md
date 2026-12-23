# opt/import33: the SAMPLING import (v0.33g) — tools kept
- ref33.cpp: Illusions' float classes as the reference for the three paths (mic / comp / line), soft clip before the S/H.
- zero33e.py: the calibration (Krikor's rule): LINE 0 = +8 dB (analog clip of a 0 dBFS clip), one fixed gain into the A/D (the
  uncompressed drum cal/drumdyn.s16 at LINE 0 peaks at -3 dBFS), MIC 0 = LINE 0's level, COMP 0 = its match + 6 dB.
  -> comp33.json -> pack/illusions/gen_tables.py (IL_LEVEL_KM/KS, IL_IMP_GAIN, IL_SOFTCLIP, IL_JACKCLAMP).
- cmp33.py <pack source folder>: pack (test_import) vs float, 3 clips x st 34/99 x 3 paths x -12..+18; last: cmp33g_results.txt.
- bench_import.cpp: import cycles in the Blackfin simulator (with opt/start.s; flags as opt/keys33/run_keys33.sh).
Superseded versions (v0.33c/d compensations): archive/cleanup_2026-12-23/import33/.
