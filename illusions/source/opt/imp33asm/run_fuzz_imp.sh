#!/bin/bash
# run_fuzz_imp.sh [source folder, default ../../pack/illusions] [seeds...]: fuzz_imp.cpp in the GNU Blackfin simulator.
# Prints, a seed a line: cases, mismatches, the first bad case (ffffffff: none), codes compared, COMP divisions, cases by path.
H="$(cd "$(dirname "$0")" && pwd)"; O=$HOME/mnt/OP1_FIELD; S="${1:-$H/../../pack/illusions}"; shift; W=$HOME/w33/impfuzz; mkdir -p $W
export PATH=$O/BLACKFIN/tc/bin:$PATH; M=$O/open-field-main/module
F="-mcpu=bf707 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -w"
bfin-elf-as $O/Illusions_OP1/opt/start.s -o $W/start.o || exit 1
for s in ${@:-1}; do
  bfin-elf-g++ $F -DSEED=$s -I"$S" -I$M -c "$H/fuzz_imp.cpp" -o $W/f$s.o || exit 1
  bfin-elf-ld -e start -Ttext 0x1000 $W/start.o $W/f$s.o -o $W/f$s.elf || exit 1
  echo "seed $s: $(timeout 175 bfin-elf-run --environment operating $W/f$s.elf 2>&1 | grep DBG | awk '{print $NF}' | tr '\n' ' ')"
done
