#!/usr/bin/env bash
# Where a compile's page faults come from: every fault recorded with its code address and data address, summed by
# the faulting function. Usage: bp-faults.sh COMPILER OUTDIR UNIT...   (under exclusive.sh; UNIT as in options.sh,
# or a .c path)
set -uo pipefail
compiler=$(realpath -- "$1"); out=$(realpath -m -- "$2"); shift 2
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
mkdir -p "$out"
source "$kit/options.sh"
cd "$kit/raddebugger/build"
for unit in "$@"; do
    if [[ $unit == *.c ]]; then file=$unit; else file=../src/$unit.c; fi
    name=$(basename "$file" .c)
    args=("${rad_flags[@]}" "$file" -o /dev/shm/3743-claude-rad-faults.o)
    taskset -c 2 "$compiler" "${args[@]}" || echo "$name: FAILED"
    taskset -c 2 perf record -q -e page-faults -c 1 -d -o /dev/shm/3743-claude-rad-faults.data "$compiler" "${args[@]}" 2>/dev/null
    perf report -i /dev/shm/3743-claude-rad-faults.data --no-children --sort symbol -q --stdio -F sample,sym 2>/dev/null | sort -rn > "$out/$name.by-symbol"
    perf script -i /dev/shm/3743-claude-rad-faults.data -F ip,sym,addr 2>/dev/null > "$out/$name.script"
    taskset -c 2 perf stat -x, -r 20 -e page-faults,minor-faults,major-faults,cycles:k -o "$out/$name.stat" "$compiler" "${args[@]}"
    rm -f /dev/shm/3743-claude-rad-faults.data /dev/shm/3743-claude-rad-faults.o
    echo "$name: $(head -1 "$out/$name.by-symbol")"
done
