# bench8.sh <dir with illusions_dsp.h + illusions_tables.h> [asm]: the simulator's CYCLES a mono render (average and peak
# over 32 blocks): RESO 0; RESO 40; pp fwd; a held fade (gain 0); VOLUME +12 dB; +24 dB with pp fwd. asm: "asm" to link
# gen_filt.py's assembly (and build with IL_ASM). The simulator counts the pipeline's stalls (a 32-bit multiply 3 cycles,
# a taken branch 4 or 8), not the unit's memory or interrupts: the unit's own log decides "cycles".
set -e
H="$(cd "$(dirname "$0")" && pwd)"; BFIN=${BFIN:-/home/claude/bfin}; D=$(mktemp -d); export PATH=$BFIN/tc/bin:$PATH
F="-mcpu=bf707 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -Wall -Werror -Wno-unused-variable -Wno-unused-function"
X=""; DEF=""
if [ "$2" = asm ]; then python3 "$H/gen_filt.py" $D/filt.s; bfin-elf-as $D/filt.s -o $D/filt.o; X=$D/filt.o; DEF=-DIL_ASM; fi
HF=""; grep -q "il_u32 fade;" "$1/illusions_dsp.h" && HF=-DIL_HAS_FADE
bfin-elf-g++ $F $DEF $HF -I"$1" -c "$H/bench8.cpp" -o $D/bench8.o && bfin-elf-as "$H/../start.s" -o $D/start.o
bfin-elf-ld -e start -Ttext 0x1000 $D/start.o $D/bench8.o $X -o $D/bench8.elf
$BFIN/work/sim/sim/bfin/run --environment operating $D/bench8.elf 2>&1 | grep DBG | python3 -c "import sys; print(' '.join(str(int(l.split()[-1],16)) for l in sys.stdin))"
