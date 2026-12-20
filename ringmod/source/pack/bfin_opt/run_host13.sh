# run_host13.sh: v0.13's C at v0.12's settings against v0.12's C (ref_v012/), every sample and state word (the state
# up to the carrier arrays; v0.13's own words come after them). Default settings only: sine waves, NORMAL / INPUT AS
# CARRIER, PHASE RST FREE / MIDI NOTE, LO / HI, the carrier free, DRIVE 0..87.
set -e; H="$(cd "$(dirname "$0")" && pwd)"; D=$(mktemp -d)
g++ -O2 -DHOST -I$H/ref_v012 -c $H/tu_ref12.cpp -o $D/r.o
g++ -O2 -DHOST -I$H/.. -c $H/tu_new.cpp -o $D/n.o
g++ -O2 -DHOST -DBLOCKS=${1:-600} -DCASES=${2:-48} -DFUZZ=${3:-100000} $H/bitexact13.cpp $D/r.o $D/n.o -o $D/be && $D/be | paste -sd' '
