#!/usr/bin/env bash
# Where a unit's whole process spends its cycles (user and kernel): perf record of ten compiles, the report by symbol
# sorted by overhead. Usage: bp-prof.sh COMPILER OUT UNIT|FILE.c...
set -uo pipefail
compiler=$(realpath -- "$1"); out=$(realpath -m -- "$2"); shift 2
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
mkdir -p "$out"
source "$kit/options.sh"
cd "$kit/raddebugger/build"
for unit in "$@"; do
    if [[ $unit == *.c ]]; then file=$unit; else file=../src/$unit.c; fi
    name=$(basename "$file" .c)
    data=/dev/shm/3743-claude-rad-prof.data
    taskset -c 2 perf record -q -e cycles -c 20011 -o "$data" -- bash -c 'for i in 1 2 3 4 5 6 7 8 9 10; do "$@" -o /dev/shm/3743-claude-rad-prof.o; done' _ "$compiler" "${rad_flags[@]}" "$file" 2>/dev/null
    perf report -i "$data" --no-children --comm compiler --sort dso,symbol --stdio 2>/dev/null | grep -v '^#' | grep -v '^$' | head -70 > "$out/$name.report"
    rm -f "$data" /dev/shm/3743-claude-rad-prof.o
    echo "$name: $(head -3 "$out/$name.report" | tr -s ' ' | tr '\n' ';')"
done
