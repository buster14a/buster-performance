#!/usr/bin/env bash
# The identifier table's grows timed by phase (rdtsc), five runs of each RAD unit on CPU 2.
set -uo pipefail
compiler=$(realpath -- "$1")
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
cd "$kit/raddebugger/build"
for unit in "${rad_units[@]}"; do
    for run in 1 2 3 4 5; do
        echo "== $unit $run"
        taskset -c 2 "$compiler" "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-claude-rad-growt.o 2>&1 | grep '^grow'
    done
done
rm -f /dev/shm/3743-claude-rad-growt.o
