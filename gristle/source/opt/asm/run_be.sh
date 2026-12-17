# run_be.sh <dir with gristle_dsp.h + gristle_tables.h> [CASES] [BLOCKS] [FIRST]: the assembly (gen_bfin.py) against the
# C (gz_frames_c) of the same gristle_dsp.h in the GNU Blackfin simulator: blocks, frames, blocks differing, states
# differing, the first case*1000+block that differs (-1: none).
set -e
H="$(cd "$(dirname "$0")" && pwd)"; BFIN=${BFIN:-/home/claude/bfin}; D=$(mktemp -d); export PATH=$BFIN/tc/bin:$PATH
F="-mcpu=bf707 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -Wall -Werror -Wno-unused-variable -Wno-unused-function"
python3 "$H/gen_bfin.py" $D/g.s; bfin-elf-as $D/g.s -o $D/g.o; bfin-elf-as "$H/../sim/start.s" -o $D/s.o
bfin-elf-g++ $F -DREF_H="\"$1/gristle_dsp.h\"" -DNEW_H="\"$1/gristle_dsp.h\"" -DNEW_ASM -DCASES=${2:-64} -DBLOCKS=${3:-24} -DFIRST=${4:-0} -c "$H/bitexact.cpp" -o $D/b.o
bfin-elf-ld -e start -Ttext 0x1000 $D/s.o $D/b.o $D/g.o -o $D/b.elf
bfin-elf-objdump -d $D/g.o > $D/g.dis; python3 "$H/check_loops.py" $D/g.dis >&2
$BFIN/work/sim/sim/bfin/run --environment operating $D/b.elf 2>&1 | grep DBG | python3 -c "import sys; print(' '.join(str(int(l.split()[-1],16) - (1<<32 if int(l.split()[-1],16) >= 1<<31 else 0)) for l in sys.stdin))"
