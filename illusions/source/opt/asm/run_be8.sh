# run_be8.sh [BLOCKS]: v0.8 against v0.7 to the bit, every sample and the voice state (bitexact8.cpp: 216 cases).
#   1. on the computer: v0.8's C (the two passes) against v0.7's C
#   2. in the GNU Blackfin simulator: v0.8 with the hand-written assembly against v0.7's C, both built for the Blackfin
# Needs pack/illusions (v0.8) and pack/illusions/_v7_backup (v0.7), the toolchain and simulator (../build_bfin_toolchain.sh)
# in $BFIN (default /home/claude/bfin). BLOCKS 700 = the full proof (~20 min in the simulator); 30 = a quick check.
set -e
H="$(cd "$(dirname "$0")" && pwd)"; P="$H/../../pack/illusions"; BFIN=${BFIN:-/home/claude/bfin}; D=$(mktemp -d)
cmp -s "$P/illusions_tables.h" "$P/_v7_backup/illusions_tables.h" || { echo "the tables differ from v0.7's: build tables_ref.h too"; exit 1; }
sed 's/"illusions_tables.h"/"tables.h"/; s/#pragma once//' "$P/_v7_backup/illusions_dsp.h" > $D/dsp_ref.h
sed 's/"illusions_tables.h"/"tables.h"/; s/#pragma once//' "$P/illusions_dsp.h" > $D/dsp_new.h
sed 's/#pragma once//' "$P/illusions_tables.h" > $D/tables.h
cp "$H/bitexact8.cpp" "$H/../start.s" $D/
python3 "$H/gen_filt.py" $D/filt.s $D/filt.h
cmp -s $D/filt.h "$P/illusions_filt_bfin.h" || { echo "pack/illusions/illusions_filt_bfin.h is not gen_filt.py's: write it again (python3 gen_filt.py x.s ../../pack/illusions/illusions_filt_bfin.h)"; exit 1; }
cd $D
echo "computer (C against C):"
g++ -DHOST -DBLOCKS=${1:-700} -O2 -std=gnu++11 -Wall -Wno-unused bitexact8.cpp -o be8 && ./be8 | tail -6 | tr '\n' ' '; echo
export PATH=$BFIN/tc/bin:$PATH
F="-mcpu=bf707 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -Wall -Wno-unused-variable -Wno-unused-function"
bfin-elf-as start.s -o start.o && bfin-elf-as filt.s -o filt.o
bfin-elf-g++ $F -DIL_ASM -DBLOCKS=${1:-700} -c bitexact8.cpp -o be8.o && bfin-elf-ld -e start -Ttext 0x1000 start.o be8.o filt.o -o be8.elf
echo "simulator (asm against v0.7's C): cases, samples, samples that differ, states that differ, rests, mono blocks"
$BFIN/work/sim/sim/bfin/run --environment operating be8.elf 2>&1 | grep DBG | python3 -c "import sys; print(' '.join(str(int(l.split()[-1],16)-(1<<32 if int(l.split()[-1],16)>>31 else 0)) for l in sys.stdin))"
