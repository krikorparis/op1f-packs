#!/bin/bash
# mutants_keys33.sh: faults planted one at a time in a copy of illusions_keys.h; test_keys33 must see each (differences > 0).
H="$(cd "$(dirname "$0")" && pwd)"; S="$H/../../pack/illusions"; W=$HOME/w33/mut
M=( 'R1 = 1;\nR0 = R0 ^ R1;|R1 = 2;\nR0 = R0 ^ R1;'  'R2 = R2 + R1;\nR1 = 6;|R2 = R2 + R1;\nR1 = 5;'  'R0 = 4;\n[P0] = R0;|R0 = 3;\n[P0] = R0;'
    'R1 = R1 & R2;\n" ILK_ADDR(P2, "_ilk_drop_layer")|R1 = R1 \& R3;\n" ILK_ADDR(P2, "_ilk_drop_layer")'  'R1 = 0;\nCC = R0 <= R1;|R1 = 1;\nCC = R0 <= R1;'  'ILK_ADDR(P1, "_ilk_turned_shift") "JUMP|ILK_ADDR(P1, "_ilk_turned") "JUMP' )
for i in "${!M[@]}"; do
  rm -rf $W; mkdir -p $W; cp $S/* $W/
  python3 - "$W/illusions_keys.h" "${M[$i]}" <<'P'
import sys; p, m = sys.argv[1], sys.argv[2]; a, b = m.split('|'); b = b.replace('\\&','&')
s = open(p).read(); assert s.count(a) >= 1, a; open(p, 'w').write(s.replace(a, b, 1))
P
  r=$($H/run_keys33.sh $W | awk '$1=="200"||$1=="201"{s+=$2} END{print s}')
  echo "mutant $i: differences $r"
done
