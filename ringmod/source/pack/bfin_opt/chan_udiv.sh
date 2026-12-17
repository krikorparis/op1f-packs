# chan_udiv.sh: the channel routine alone (cycles a call: quiet / -12 dB / full scale, cool and hot loops), then
# rm_udiv_bfin against rm_udiv_c (60,000 random divisions) and both one's cycles.
set -e; . "$(dirname "$0")/common.sh"; D=$(mktemp -d); (cd $NEW && python3 gen_rm.py $D/chan.s ringmod_chan_bfin.h)
bfin-elf-as $H/start.s -o $D/s.o; bfin-elf-gcc -mcpu=bf707 -O2 -ffreestanding -c $H/divs.c -o $D/d.o
bfin-elf-g++ $F -DRM_ASM -I$NEW -c $H/chanbench.cpp -o $D/c.o && bfin-elf-ld -e start -Ttext 0x1000 $D/s.o $D/c.o -o $D/c.elf
$SIM $D/c.elf 2>&1 | grep DBG | python3 -c "
import sys; v=[int(l.split()[-1],16) for l in sys.stdin]
names=['quiet cool','quiet hot','-12dB cool','-12dB hot','FS cool','FS hot']
for i in range(6): print('%-12s %5d cycles a call, %2d past the rails'%(names[i],v[2*i],v[2*i+1]))"
bfin-elf-g++ $F -DRM_ASM -I$NEW -c $H/udivsim.cpp -o $D/u.o && bfin-elf-ld -e start -Ttext 0x1000 $D/s.o $D/u.o $D/d.o -o $D/u.elf
$SIM $D/u.elf 2>&1 | grep DBG | python3 -c "import sys; v=[int(l.split()[-1],16) for l in sys.stdin]; print('divisions %d, differ %d, asm %d cycles, C %d cycles (sh 32)'%tuple(v))"
