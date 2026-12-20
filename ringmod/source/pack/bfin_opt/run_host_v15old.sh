# run_host_v15old.sh [BLOCKS] [CASES] (v0.15): on the computer, v0.15's C against v0.14c's C (OLD=<v0.14c source dir>)
# at every setting v0.14 had (bitexact_v13.cpp -DV14_ONLY). Prints: samples, that differ, state words, that differ.
set -e; H="$(cd "$(dirname "$0")" && pwd)"; D=$(mktemp -d); OLD=${OLD:?pass OLD=<v0.14c source dir>}
g++ -O2 -DHOST -I$H/.. -c $H/tu_new.cpp -o $D/n.o
g++ -O2 -DHOST -I$OLD -c $H/tu_c13.cpp -o $D/c.o
g++ -O2 -DHOST -DV14_ONLY -DBLOCKS=${1:-600} -DCASES=${2:-64} $H/bitexact_v13.cpp $D/n.o $D/c.o -o $D/v && $D/v | paste -sd' '
