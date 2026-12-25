#!/bin/bash
# run_keys42.sh (v0.42): test_keys42.cpp (illusions_input's assembly against its C) built for the Blackfin and run in the GNU simulator.
# Usage: run_keys33.sh [source folder, default ../../pack/illusions]
H="$(cd "$(dirname "$0")" && pwd)"; O=$HOME/mnt/OP1_FIELD; S="${1:-$H/../../pack/illusions}"; W=$HOME/w42/keys; mkdir -p $W
export PATH=$O/BLACKFIN/tc/bin:$PATH; M=$O/open-field-main/module
F="-mcpu=bf707 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -w"
bfin-elf-as $O/Illusions_OP1/opt/start.s -o $W/start.o || exit 1
bfin-elf-g++ $F -I"$S" -I"$H" -I$M -c "$H/test_keys42.cpp" -o $W/t.o || exit 1
bfin-elf-ld -e start -Ttext 0x1000 $W/start.o $W/t.o -o $W/t.elf || exit 1
timeout 175 bfin-elf-run --environment operating $W/t.elf 2>&1 | grep DBG | awk '{print $NF}' | python3 -c "
import sys; v=[int(l,16) for l in sys.stdin]
for i in range(0,len(v)-1,2): print('%03x %d'%(v[i],v[i+1]))"
