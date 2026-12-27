#!/bin/bash
# run_empty48.sh <source folder>: the empty sampler's pages. 1: simulator, pg_quiet stays 0. 2: test_held with the address checker.
H="$(cd "$(dirname "$0")" && pwd)"; O="$H/../../.."; S="$(cd "$1" && pwd)"; export PATH=$O/BLACKFIN/tc/bin:$PATH; M=$O/open-field-main/module; W=$HOME/empty48; mkdir -p $W
F="-mcpu=bf707 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -w -I$S -I$M -include $S/glue_prelude.h"
bfin-elf-as "$H/../start.s" -o $W/st.o && bfin-elf-g++ $F -c $M/build_r6b_paint.cpp -o $W/p.o && bfin-elf-g++ $F -DHOW=2 -c "$H/test_empty48.cpp" -o $W/t.o && bfin-elf-ld -e start -Ttext 0x1000 $W/st.o $W/t.o $W/p.o -o $W/t.elf || exit 1
bfin-elf-run --environment operating $W/t.elf 2>&1 | grep "R0 = " | awk '{print $NF}' | grep -v ':(' | python3 -c "
import sys; v=[int(l,16) for l in sys.stdin]; r=[v[i:i+4] for i in range(0,len(v)-3,4)]
print('simulator:', 'OK' if len(r)==8 and not any(x[2] for x in r) and len({x[3] for x in r})>3 else 'FAIL', [(x[0],hex(x[2])) for x in r])"
G="g++ -std=gnu++11 -w -DOP1F_HOST -I$M -I$S -include $S/glue_prelude.h"
$G -O1 -g -fsanitize=address -c $S/test_held.cpp -o $W/th.o && $G -O2 -c $M/build_r6b_paint.cpp -o $W/pa.o && g++ -fsanitize=address $W/th.o $W/pa.o -o $W/th || exit 1
cd $W && ./th > th.txt 2>&1 && echo "address checker: OK, $(tail -1 th.txt)" || { echo "address checker: FAIL"; grep -m1 ERROR th.txt | cut -c1-100; }
