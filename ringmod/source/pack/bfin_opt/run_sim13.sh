# run_sim.sh [BLOCKS] [CASES] [FUZZ]: the proof. bitexact.cpp in the GNU Blackfin simulator: v0.11's C (ref_v011/) against
# v0.12 with the assembly (.., RM_ASM: gen_rm.py writes ringmod_chan_bfin.h first). Prints: samples, samples that differ,
# state words, state words that differ, hot blocks, mono-shortcut blocks, fuzz runs, fuzz runs the C took (MIX ramp out
# of 1..32767), fuzz runs that differ. Full proof: 400 48 10000 (about 1.5 min).
set -e; . "$(dirname "$0")/common.sh"; D=$(mktemp -d)
(cd $NEW && python3 gen_rm.py $D/chan.s ringmod_chan_bfin.h)
bfin-elf-g++ $F -I$H/ref_v012 -c $H/tu_ref12.cpp -o $D/r.o
bfin-elf-g++ $F -DRM_ASM -I$NEW -c $H/tu_new.cpp -o $D/n.o
bfin-elf-g++ $F -DBLOCKS=${1:-200} -DCASES=${2:-48} -DFUZZ=${3:-3000} -c $H/bitexact13.cpp -o $D/b.o
bfin-elf-gcc -mcpu=bf707 -O2 -ffreestanding -c $H/divs.c -o $D/d.o
bfin-elf-as $H/start.s -o $D/s.o
bfin-elf-ld -e start -Ttext 0x1000 $D/s.o $D/b.o $D/r.o $D/n.o $D/d.o -o $D/be.elf
$SIM $D/be.elf 2>&1 | grep -E "DBG|rror|xcept" | python3 -c "import sys; print(' '.join(str(int(l.split()[-1],16) if 'DBG' in l else l.strip()) for l in sys.stdin))"
