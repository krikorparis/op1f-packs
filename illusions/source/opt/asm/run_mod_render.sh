# run_mod_render.sh [<dir with illusions_dsp.h + illusions_tables.h> (pack/illusions)] [<gen_filt.py> (this folder's)]: mod_render.cpp in the GNU
# Blackfin simulator. Prints: cases, samples, samples that differ, voice states that differ, SYNC restarts seen (FWD).
set -e
H="$(cd "$(dirname "$0")" && pwd)"; S="${1:-$H/../../pack/illusions}"; G="${2:-$H/gen_filt.py}"; BFIN=${BFIN:-/home/claude/bfin}; D=$(mktemp -d); export PATH=$BFIN/tc/bin:$PATH
sed 's/"illusions_tables.h"/"tables.h"/; s/#pragma once//' "$S/illusions_dsp.h" > $D/dsp_new.h; sed 's/#pragma once//' "$S/illusions_tables.h" > $D/tables.h
cp "$H/mod_render.cpp" "$H/../start.s" $D/; (cd $(dirname "$G") && python3 "$G" $D/filt.s); cd $D
F="-mcpu=bf707 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -Wall -Wno-unused-variable -Wno-unused-function"
bfin-elf-as start.s -o start.o && bfin-elf-as filt.s -o filt.o && bfin-elf-g++ $F -c mod_render.cpp -o mr.o && bfin-elf-ld -e start -Ttext 0x1000 start.o mr.o filt.o -o mr.elf
$BFIN/work/sim/sim/bfin/run --environment operating mr.elf 2>&1 | grep DBG | python3 -c "import sys; print(' '.join(str(int(l.split()[-1],16)-(1<<32 if int(l.split()[-1],16)>>31 else 0)) for l in sys.stdin))"
