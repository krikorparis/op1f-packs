# run_sim_v13.sh [BLOCKS] [CASES]: v0.13's new features in the GNU Blackfin simulator, the assembly (RM_ASM) against the
# C reference compiled for the Blackfin, every sample and state word (bitexact_v13.cpp). Prints: samples, that differ,
# state words, that differ. Full proof: 400 64.
set -e; . "$(dirname "$0")/common.sh"; D=$(mktemp -d)
(cd $NEW && python3 gen_rm.py $D/chan.s ringmod_chan_bfin.h)
bfin-elf-g++ $F -DRM_ASM -I$NEW -c $H/tu_new.cpp -o $D/n.o
bfin-elf-g++ $F -I$NEW -c $H/tu_c13.cpp -o $D/c.o
bfin-elf-g++ $F -DBLOCKS=${1:-200} -DCASES=${2:-32} -c $H/bitexact_v13.cpp -o $D/b.o
bfin-elf-gcc -mcpu=bf707 -O2 -ffreestanding -c $H/divs.c -o $D/d.o
bfin-elf-as $H/start.s -o $D/s.o
bfin-elf-ld -e start -Ttext 0x1000 $D/s.o $D/b.o $D/n.o $D/c.o $D/d.o -o $D/v.elf
$SIM $D/v.elf 2>&1 | grep -E "DBG|rror|xcept" | python3 -c "import sys; print(' '.join(str(int(l.split()[-1],16) if 'DBG' in l else l.strip()) for l in sys.stdin))"
