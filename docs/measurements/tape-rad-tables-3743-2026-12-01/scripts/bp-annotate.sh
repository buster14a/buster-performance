#!/usr/bin/env bash
# perf annotate of one symbol over a few compiles of one unit. Usage: bp-annotate.sh COMPILER UNIT SYMBOL OUT [RUNS]   (under exclusive.sh)
set -uo pipefail
compiler=$(realpath -- "$1"); unit=$2; symbol=$3; out=$(realpath -m -- "$4"); runs=${5:-6}
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
cd "$kit/raddebugger/build"
rm -f /dev/shm/3743-claude-rad-ann-*.data
for i in $(seq 1 "$runs"); do
    taskset -c 2 perf record -q -e cycles:u -c 100003 -o "/dev/shm/3743-claude-rad-ann-$i.data" "$compiler" "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-claude-rad-ann.o 2>/dev/null
done
perf annotate -i /dev/shm/3743-claude-rad-ann-1.data --stdio -s "$symbol" 2>/dev/null > "$out"
rm -f /dev/shm/3743-claude-rad-ann-*.data /dev/shm/3743-claude-rad-ann.o
grep -c . "$out"
