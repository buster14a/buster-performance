#!/usr/bin/env bash
# One function's annotate (with source lines) for a unit: perf record of twenty compiles. Usage: bp-annot.sh COMPILER OUT FILE.c FUNCTION
set -uo pipefail
compiler=$(realpath -- "$1"); out=$(realpath -m -- "$2"); file=$3; fn=$4
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
mkdir -p "$out"
source "$kit/options.sh"
cd "$kit/raddebugger/build"
data=/dev/shm/3743-claude-rad-annot.data
taskset -c 2 perf record -q -e cycles:u -c 10007 -o "$data" -- bash -c 'for i in $(seq 20); do "$@" -o /dev/shm/3743-claude-rad-annot.o; done' _ "$compiler" "${rad_flags[@]}" "$file" 2>/dev/null
perf annotate -i "$data" --stdio -l -s "$fn" 2>/dev/null > "$out/$fn.annotate"
perf report -i "$data" --no-children --sort symbol --stdio 2>/dev/null | grep -v '^#' | grep -v '^$' | head -20 > "$out/report.txt"
rm -f "$data" /dev/shm/3743-claude-rad-annot.o
