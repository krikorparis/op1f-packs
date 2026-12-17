# run_host.sh: the same comparison on the computer (C against C: v0.12's C reference against v0.11), bigger.
set -e; H="$(cd "$(dirname "$0")" && pwd)"; D=$(mktemp -d)
g++ -O2 -DHOST -I$H/ref_v011 -c $H/tu_ref.cpp -o $D/r.o
g++ -O2 -DHOST -I$H/.. -c $H/tu_new.cpp -o $D/n.o
g++ -O2 -DHOST -DBLOCKS=${1:-600} -DCASES=${2:-48} -DFUZZ=${3:-100000} $H/bitexact.cpp $D/r.o $D/n.o -o $D/be && $D/be | paste -sd' '
