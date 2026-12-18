# run_fuzz8.sh: fuzz8.cpp in the GNU Blackfin simulator: each hand-written routine against its C (illusions_dsp.h v0.8).
# Prints: the filter's trials with a stage past the clamp, the filter's failures, the line trials with a crossfade (v0.10), then the failures of il_line_m,
# il_line_x, il_line_b and (v0.18) il_line_bf (0 0 0 0 after the count: all equal). A failing trial prints -1000000 - trial (filter) or
# -2000000 - trial (line).
set -e
H="$(cd "$(dirname "$0")" && pwd)"; P="$H/../../pack/illusions"; BFIN=${BFIN:-/home/claude/bfin}; D=$(mktemp -d); export PATH=$BFIN/tc/bin:$PATH
sed 's/"illusions_tables.h"/"tables.h"/; s/#pragma once//' "$P/illusions_dsp.h" > $D/dsp_new.h; sed 's/#pragma once//' "$P/illusions_tables.h" > $D/tables.h
cp "$H/fuzz8.cpp" "$H/../start.s" $D/; python3 "$H/gen_filt.py" $D/filt.s; cd $D
F="-mcpu=bf707 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -Wall -Wno-unused-variable -Wno-unused-function"
bfin-elf-as start.s -o start.o && bfin-elf-as filt.s -o filt.o && bfin-elf-g++ $F -DIL_ASM -c fuzz8.cpp -o fuzz8.o && bfin-elf-ld -e start -Ttext 0x1000 start.o fuzz8.o filt.o -o fuzz8.elf
$BFIN/work/sim/sim/bfin/run --environment operating fuzz8.elf 2>&1 | grep DBG | python3 -c "import sys; print(' '.join(str(int(l.split()[-1],16)-(1<<32 if int(l.split()[-1],16)>>31 else 0)) for l in sys.stdin))"
