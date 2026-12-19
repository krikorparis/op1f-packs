# run_sim.sh: Korggu in the GNU Blackfin simulator (the toolchain and simulator of The Ring's bfin_opt/
# build_bfin_toolchain.sh, at $BFIN, /home/claude/bfin by default). Prints the proof and the cycles.
set -e; H="$(cd "$(dirname "$0")" && pwd)"; BFIN=${BFIN:-/home/claude/bfin}; export PATH=$BFIN/tc/bin:$PATH
SIM="$BFIN/work/sim/sim/bfin/run --environment operating"; D=$(mktemp -d); K="$H/.."
F="-mcpu=bf707 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -Wall -Werror -Wno-unused-variable -Wno-unused-function"
bfin-elf-g++ $F -I$K -c $H/tu_c.cpp -o $D/c.o
bfin-elf-g++ $F -I$K -c $H/tu_asm.cpp -o $D/a.o
bfin-elf-g++ $F -DKG_ASM -I$K -I$H -c $H/sim_main.cpp -o $D/m.o
bfin-elf-gcc -mcpu=bf707 -O2 -ffreestanding -c $H/divs.c -o $D/d.o
bfin-elf-gcc -mcpu=bf707 -O2 -ffreestanding -c $H/lib64.c -o $D/l.o
bfin-elf-as -mcpu=bf707 $H/start.s -o $D/s.o
bfin-elf-as -mcpu=bf707 $K/korggu_bfin.s -o $D/k.o
bfin-elf-ld -e start -Ttext 0x1000 $D/s.o $D/m.o $D/c.o $D/a.o $D/k.o $D/d.o $D/l.o -o $D/sim.elf
$SIM $D/sim.elf 2>&1 | grep -E "DBG|rror|xcept" | python3 -c "
import sys
v=[]
for l in sys.stdin:
    if 'DBG' in l: x=int(l.split()[-1],16); v.append(x-(1<<32) if x>=1<<31 else x)
    else: print(l.strip())
print('sums: %d runs, %d differ'%(v[0],v[1])); print('audio pass (take, zero): %d samples differ'%v[2])
i=3
for n in range(12): print('  %8.2f Hz: %+9.2f cents from A4, %6d cycles (assembly)'%(v[i]/100.0, v[i+1]/100.0, v[i+2])); i+=3
print('ear, 48 notes: %d answers differ (C vs assembly), %d heard; C %d at most, %d on average; assembly %d at most, %d on average'%tuple(v[i:i+6])); i+=6
print('audio pass: muted %d, a switch\'s fade %d, thru %d cycles a block'%tuple(v[i:i+3]))"
