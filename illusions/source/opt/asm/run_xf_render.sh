# run_xf_render.sh: xf_render.cpp in the GNU Blackfin simulator: v0.10's renders with the loop's crossfade, its C against
# its assembly. Prints: cases, samples, samples that differ, voice states that differ, blocks with a crossfade on.
set -e
H="$(cd "$(dirname "$0")" && pwd)"; P="$H/../../pack/illusions"; BFIN=${BFIN:-/home/claude/bfin}; D=$(mktemp -d); export PATH=$BFIN/tc/bin:$PATH
sed 's/"illusions_tables.h"/"tables.h"/; s/#pragma once//' "$P/illusions_dsp.h" > $D/dsp_new.h; sed 's/#pragma once//' "$P/illusions_tables.h" > $D/tables.h
cp "$H/xf_render.cpp" "$H/../start.s" $D/; python3 "$H/gen_filt.py" $D/filt.s; cd $D
F="-mcpu=bf707 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -Wall -Wno-unused-variable -Wno-unused-function"
bfin-elf-as start.s -o start.o && bfin-elf-as filt.s -o filt.o && bfin-elf-g++ $F -c xf_render.cpp -o xr.o && bfin-elf-ld -e start -Ttext 0x1000 start.o xr.o filt.o -o xr.elf
$BFIN/work/sim/sim/bfin/run --environment operating xr.elf 2>&1 | grep DBG | python3 -c "import sys; print(' '.join(str(int(l.split()[-1],16)-(1<<32 if int(l.split()[-1],16)>>31 else 0)) for l in sys.stdin))"
