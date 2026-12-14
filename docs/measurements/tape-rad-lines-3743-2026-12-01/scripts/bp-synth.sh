#!/usr/bin/env bash
# Synthetic system headers' per-item costs: perf stat -r 40 of each unit (user and kernel cycles, instructions) on CPU 2.
# Usage: bp-synth.sh COMPILER OUT
set -uo pipefail
compiler=$(realpath -- "$1"); out=$(realpath -m -- "$2")
mkdir -p "$out"
cd ~/buster-fast-bench/3743-claude-rad/synth
for u in e defs fns ifs coms e; do
    taskset -c 2 "$compiler" -c --tape -w -O0 -isystem sys $u.c -o /dev/shm/3743-claude-rad-synth.o
    taskset -c 2 perf stat -x, -r 40 -e cycles:u,cycles:k,instructions:u,page-faults -- "$compiler" -c --tape -w -O0 -isystem sys $u.c -o /dev/shm/3743-claude-rad-synth.o 2> "$out/$u.stat"
done
rm -f /dev/shm/3743-claude-rad-synth.o
