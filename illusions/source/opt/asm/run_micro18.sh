# run_micro18.sh: micro18.cpp in the GNU Blackfin simulator: the cycles of the line routines on 42 DOC frames (v0.18).
set -e
H="$(cd "$(dirname "$0")" && pwd)"; S="${1:-$H/../../pack/illusions}"; G="${2:-$H/gen_filt.py}"; BFIN=${BFIN:-/home/claude/bfin}; D=$(mktemp -d); export PATH=$BFIN/tc/bin:$PATH
sed 's/"illusions_tables.h"/"tables.h"/; s/#pragma once//' $S/illusions_dsp.h > $D/dsp_new.h; sed 's/#pragma once//' $S/illusions_tables.h > $D/tables.h; cp "$H/micro18.cpp" "$H/../start.s" $D/; (cd $(dirname $G) && python3 $G $D/filt.s); cd $D
F="-mcpu=bf707 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -Wall -Wno-unused-variable -Wno-unused-function"
bfin-elf-as start.s -o start.o && bfin-elf-as filt.s -o filt.o && bfin-elf-g++ $F -DIL_ASM -c micro18.cpp -o m.o && bfin-elf-ld -e start -Ttext 0x1000 start.o m.o filt.o -o m.elf && $BFIN/work/sim/sim/bfin/run --environment operating m.elf 2>&1 | grep DBG | python3 -c "
import sys; v=[int(l.split()[-1],16) for l in sys.stdin]
n=['il_line_m (FWD, no mod)','il_line_x (FWD)','fast ring','fast fm','fast am','fast sync','il_line_b (FWD +3 dB, no mod)','il_line_bf (the same)','fast+boost ring','fast+boost fm','fast+boost am','fast+boost sync','1 frame (cut)','il_line_x (pp)','gen ring','gen fm','gen am','gen sync','il_line_b (pp +3 dB)','gen+boost ring','gen+boost fm','gen+boost am','gen+boost sync']
for k,x in zip(n,v): print(f'{k:30s} {x:6d}  {x/42:6.1f}/frame')"
