# run_sim_v15old.sh [BLOCKS] [CASES] (v0.15, 2026-12-20): v0.15 with the assembly (RM_ASM, ..) against v0.14c's C
# (OLD=, by default ../../ringmod of a copy holding v0.14c: pass OLD=<v0.14c source dir>) built for the Blackfin, at
# every setting v0.14 had (RANGE +LO / LO / HI: bitexact_v13.cpp -DV14_ONLY), every sample and state word. 0 differ =
# v0.15 sounds as v0.14c to the bit outside RANGE NOTE. Prints: samples, that differ, state words, that differ.
set -e; . "$(dirname "$0")/common.sh"; D=$(mktemp -d); OLD=${OLD:?pass OLD=<v0.14c source dir>}
(cd $NEW && python3 gen_rm.py $D/chan.s ringmod_chan_bfin.h)
bfin-elf-g++ $F -DRM_ASM -I$NEW -c $H/tu_new.cpp -o $D/n.o
bfin-elf-g++ $F -I$OLD -c $H/tu_c13.cpp -o $D/c.o
bfin-elf-g++ $F -DV14_ONLY -DBLOCKS=${1:-200} -DCASES=${2:-32} -c $H/bitexact_v13.cpp -o $D/b.o
bfin-elf-gcc -mcpu=bf707 -O2 -ffreestanding -c $H/divs.c -o $D/d.o
bfin-elf-as $H/start.s -o $D/s.o
bfin-elf-ld -e start -Ttext 0x1000 $D/s.o $D/b.o $D/n.o $D/c.o $D/d.o -o $D/v.elf
$SIM $D/v.elf 2>&1 | grep -E "DBG|rror|xcept" | python3 -c "import sys; print(' '.join(str(int(l.split()[-1],16) if 'DBG' in l else l.strip()) for l in sys.stdin))"
