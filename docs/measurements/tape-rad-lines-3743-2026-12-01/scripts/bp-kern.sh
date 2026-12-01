#!/usr/bin/env bash
# A unit's kernel cycles by entry point: perf record -g of kernel cycles over ten compiles, inclusive (children) report.
set -uo pipefail
compiler=$(realpath -- "$1"); out=$(realpath -m -- "$2"); shift 2
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
mkdir -p "$out"
source "$kit/options.sh"
cd "$kit/raddebugger/build"
for unit in "$@"; do
    if [[ $unit == *.c ]]; then file=$unit; else file=../src/$unit.c; fi
    name=$(basename "$file" .c)
    data=/dev/shm/3743-claude-rad-kern.data
    taskset -c 2 perf record -q -e cycles:k -c 10007 -g -o "$data" -- bash -c 'for i in 1 2 3 4 5 6 7 8 9 10; do "$@" -o /dev/shm/3743-claude-rad-kern.o; done' _ "$compiler" "${rad_flags[@]}" "$file" 2>/dev/null
    perf report -i "$data" --children --comm compiler --sort symbol --stdio -g none 2>/dev/null | grep -v '^#' | grep -v '^$' | head -60 > "$out/$name.kern"
    perf report -i "$data" --no-children --comm compiler --sort symbol --stdio -g caller,2,callee,function,percent --percent-limit 1.5 2>/dev/null | grep -v '^#' | grep -v '^$' | head -150 > "$out/$name.kerncallers"
    rm -f "$data" /dev/shm/3743-claude-rad-kern.o
done
