# run_be13.sh [BLOCKS]: v0.13's hand-written assembly against v0.13's own C, every sample and the voice state, over
# bitexact8.cpp's 216 cases (OSC2 DETUNE drawn over 0..99). v0.13 changed the sound (oscillator 2 as the Mirage's), so
# run_be8.sh's comparison with v0.7 no longer applies; this is the same proof with v0.13's C as the reference: the
# reference is illusions_dsp.h with its assembly switched off (IL_ASM never defined for it).
#   1. on the computer: C against C (the harness itself)   2. in the GNU Blackfin simulator: asm against C
set -e
H="$(cd "$(dirname "$0")" && pwd)"; P="$H/../../pack/illusions"; BFIN=${BFIN:-/home/claude/bfin}; D=$(mktemp -d)
sed 's/"illusions_tables.h"/"tables.h"/; s/#pragma once//; s/defined(IL_ASM)/defined(IL_ASM_NEVER)/g' "$P/illusions_dsp.h" > $D/dsp_ref.h
sed 's/"illusions_tables.h"/"tables.h"/; s/#pragma once//' "$P/illusions_dsp.h" > $D/dsp_new.h
sed 's/#pragma once//' "$P/illusions_tables.h" > $D/tables.h
sed 's/b.detune = rr(101) - 50;/b.detune = rr(100);/' "$H/bitexact8.cpp" > $D/bitexact8.cpp; cp "$H/../start.s" $D/
python3 "$H/gen_filt.py" $D/filt.s $D/filt.h
cmp -s $D/filt.h "$P/illusions_filt_bfin.h" || { echo "pack/illusions/illusions_filt_bfin.h is not gen_filt.py's: write it again"; exit 1; }
cd $D
echo "computer (C against C):"
g++ -DHOST -DBLOCKS=${1:-700} -O2 -std=gnu++11 -Wall -Wno-unused bitexact8.cpp -o be8 && ./be8 | tail -6 | tr '\n' ' '; echo
export PATH=$BFIN/tc/bin:$PATH
F="-mcpu=bf707 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -Wall -Wno-unused-variable -Wno-unused-function"
bfin-elf-as start.s -o start.o && bfin-elf-as filt.s -o filt.o
bfin-elf-g++ $F -DIL_ASM -DBLOCKS=${1:-700} -c bitexact8.cpp -o be8.o && bfin-elf-ld -e start -Ttext 0x1000 start.o be8.o filt.o -o be8.elf
echo "simulator (asm against C): cases, samples, samples that differ, states that differ, rests, mono blocks"
$BFIN/work/sim/sim/bfin/run --environment operating be8.elf 2>&1 | grep DBG | python3 -c "import sys; print(' '.join(str(int(l.split()[-1],16)-(1<<32 if int(l.split()[-1],16)>>31 else 0)) for l in sys.stdin))"
