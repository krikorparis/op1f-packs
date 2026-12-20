# bench.sh [v011]: the simulator's CYCLES a 64-frame block (rm_block_clock), average over 32 blocks after 268 and peak.
# "v011" measures ref_v011/ (v0.11's C) instead of the pack (v0.12 with the assembly). Not the unit's numbers: the
# simulator counts the pipeline (32-bit multiply 3 cycles, taken branch 8), not memory waits, address-register stalls
# or interrupts (the unit ran ~1.2-1.5x the simulator in the illusions pack's logs).
set -e; . "$(dirname "$0")/common.sh"; D=$(mktemp -d)
if [ "$1" = v011 ]; then DIR=$REF; DEF=""; else DIR=$NEW; DEF=-DRM_ASM; (cd $NEW && python3 gen_rm.py $D/chan.s ringmod_chan_bfin.h); fi
bfin-elf-g++ $F $DEF -I"$DIR" -c "$H/bench13.cpp" -o $D/b.o && bfin-elf-as "$H/start.s" -o $D/s.o
bfin-elf-ld -e start -Ttext 0x1000 $D/s.o $D/b.o -o $D/b.elf
$SIM $D/b.elf 2>&1 | grep DBG | python3 -c "
import sys; v=[int(l.split()[-1],16) for l in sys.stdin]
names=['mono d0','mono d100 loud','stereo d0','stereo d100 loud','stereo+offset','1 IN AS CARRIER d0','1 IN AS CARRIER d100 loud','stereo LFO locked d50','2 IN x WAVE stereo in','2 IN x WAVE mono mic','3 IN+SIG x WAVE','4 SIG AS CARRIER','4 SIG AS CARRIER d100 loud','carrier triangle','carrier triangle (2)','+LO','LFO locked + MIDI NOTE','SLOW + LFO triangle','NOTE C3 x3 AMOUNT 0','NOTE C3 x3 AMOUNT 40']
for i in range(0,len(v),2): print('%-20s avg %6d  peak %6d'%(names[i//2],v[i],v[i+1]))"
