#!/usr/bin/env bash
# Run the census build over RAD's units. Usage: bp-census.sh COMPILER OUTDIR   (under exclusive.sh)
set -uo pipefail
compiler=$(realpath -- "$1")
out=$(realpath -m -- "$2")
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
mkdir -p "$out"
source "$kit/options.sh"
cd "$kit/raddebugger/build"
export BUSTER_SCAFFOLD_IGNORE='(-W'
for unit in "${rad_units[@]}"; do
    name=$(basename "$unit")
    for i in 1 2 3 4 5; do
        BUSTER_RAD_CENSUS="$out/$name.$i.txt" taskset -c 2 "$compiler" "${rad_flags[@]}" "../src/$unit.c" -o "/dev/shm/3743-claude-rad-census.o"
    done
    echo "$name done"
done
rm -f /dev/shm/3743-claude-rad-census.o
