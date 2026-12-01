#!/usr/bin/env bash
# Which code takes a unit's page faults: perf record of every fault over five compiles, by symbol and by dso.
set -uo pipefail
compiler=$(realpath -- "$1"); out=$(realpath -m -- "$2"); shift 2
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
mkdir -p "$out"
source "$kit/options.sh"
cd "$kit/raddebugger/build"
for unit in "$@"; do
    if [[ $unit == *.c ]]; then file=$unit; else file=../src/$unit.c; fi
    name=$(basename "$file" .c)
    data=/dev/shm/3743-claude-rad-pf.data
    taskset -c 2 perf record -q -e page-faults -c 1 -d -o "$data" -- bash -c 'for i in 1 2 3 4 5; do "$@" -o /dev/shm/3743-claude-rad-pf.o; done' _ "$compiler" "${rad_flags[@]}" "$file" 2>/dev/null
    perf report -i "$data" --no-children --comm compiler --sort symbol --stdio 2>/dev/null | grep -v '^#' | grep -v '^$' | head -40 > "$out/$name.pf"
    perf report -i "$data" --no-children --comm compiler --sort dso_daddr --stdio 2>/dev/null | grep -v '^#' | grep -v '^$' | head -20 >> "$out/$name.pf"
    rm -f "$data" /dev/shm/3743-claude-rad-pf.o
done
