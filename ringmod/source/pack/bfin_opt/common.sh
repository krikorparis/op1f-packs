# common.sh: where things are. BFIN: the toolchain and simulator (build_bfin_toolchain.sh's /home/claude/bfin by default);
# NEW: the pack's sources (..); REF: v0.11's sound (ref_v011/).
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BFIN=${BFIN:-/home/claude/bfin}; NEW=${NEW:-$H/..}; REF=${REF:-$H/ref_v011}
export PATH=$BFIN/tc/bin:$PATH
SIM="$BFIN/work/sim/sim/bfin/run --environment operating"
F="-mcpu=bf707 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -Wall -Werror -Wno-unused-variable -Wno-unused-function"
