# run_fuzz.sh <dir> [TRIALS] [gen_bfin.py options]: fuzz.cpp in the GNU Blackfin simulator
set -e
H="$(cd "$(dirname "$0")" && pwd)"; BFIN=${BFIN:-/home/claude/bfin}; D=$(mktemp -d); export PATH=$BFIN/tc/bin:$PATH
F="-mcpu=bf707 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -Wall -Werror -Wno-unused-variable -Wno-unused-function"
python3 "$H/gen_bfin.py" $D/g.s $3; bfin-elf-as $D/g.s -o $D/g.o; bfin-elf-objdump -d $D/g.o > $D/g.dis; python3 "$H/check_loops.py" $D/g.dis >&2
bfin-elf-as "$H/../sim/start.s" -o $D/s.o
bfin-elf-g++ $F $FZ_DEF -DTRIALS=${2:-2000} -I"$1" -c "$H/fuzz.cpp" -o $D/f.o
bfin-elf-ld -e start -Ttext 0x1000 $D/s.o $D/f.o $D/g.o -o $D/f.elf
$BFIN/work/sim/sim/bfin/run --environment operating $D/f.elf 2>&1 | grep DBG | python3 -c "import sys; print(' '.join(str(int(l.split()[-1],16) - (1<<32 if int(l.split()[-1],16) >= 1<<31 else 0)) for l in sys.stdin))"
