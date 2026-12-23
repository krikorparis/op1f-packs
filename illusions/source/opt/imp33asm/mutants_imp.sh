#!/bin/bash
# mutants_imp.sh [source folder]: 5 one-instruction changes to illusions_imp_bfin.h; run_fuzz_imp.sh (seed 1) must find each.
H="$(cd "$(dirname "$0")" && pwd)"; S="${1:-$H/../../pack/illusions}"; T=$HOME/w33/mut
for m in "s/R1 = 14343 (X)/R1 = 14342 (X)/" "s/R0 = R0 >>> 22 ||/R0 = R0 >>> 21 ||/" "s/R3.H = 0x8C00; R3.L = 0x0000;/R3.H = 0x8E00; R3.L = 0x0000;/" "s/R3 = R3 >>> 7 ||/R3 = R3 >>> 6 ||/" "s/R0 = R0 >>> 15 || R1 = \[FP + 0\]/R0 = R0 >>> 14 || R1 = [FP + 0]/"; do
  rm -rf $T; mkdir -p $T; cp -r "$S" $T/s; sed -i "$m" $T/s/illusions_imp_bfin.h
  if cmp -s "$S/illusions_imp_bfin.h" $T/s/illusions_imp_bfin.h; then echo "NOT APPLIED: $m"; continue; fi
  echo "$m => $(bash $H/run_fuzz_imp.sh $T/s 1 | tail -1)   (2nd number: mismatches, must be > 0)"
done
