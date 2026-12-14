#!/usr/bin/env bash
# One small C file compiled with RAD's flags: counters, and a per-symbol cycle profile over many processes.
# Usage: bp-tiny.sh COMPILER OUTDIR FILE.c...   (under exclusive.sh; FILE.c paths are absolute)
set -uo pipefail
compiler=$(realpath -- "$1"); out=$(realpath -m -- "$2"); shift 2
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
mkdir -p "$out"
source "$kit/options.sh"
cd "$kit/raddebugger/build"
for file in "$@"; do
    name=$(basename "$file" .c)
    args=("${rad_flags[@]}" "$file" -o /dev/shm/3743-claude-rad-tiny.o)
    taskset -c 2 "$compiler" "${args[@]}" || echo "$name: FAILED"
    taskset -c 2 perf stat -x, -r 60 -e cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults,task-clock -o "$out/$name.stat" "$compiler" "${args[@]}"
    for i in $(seq 1 150); do
        taskset -c 2 perf record -q -e cycles:u -c 10007 -o "/dev/shm/3743-claude-rad-tiny-$i.data" "$compiler" "${args[@]}" 2>/dev/null
    done
    for i in $(seq 1 150); do
        perf report -i "/dev/shm/3743-claude-rad-tiny-$i.data" --no-children --sort symbol -q --stdio -F sample,sym 2>/dev/null
    done | awk '{n=$1; $1=""; s[$0]+=n; t+=n} END {for (k in s) printf "%8d %6.2f%% %s\n", s[k], 100*s[k]/t, k; printf "%8d total\n", t}' | sort -rn > "$out/$name.report"
    rm -f /dev/shm/3743-claude-rad-tiny-*.data /dev/shm/3743-claude-rad-tiny.o
    echo "$name: $(grep -E 'cycles:u|instructions:u' "$out/$name.stat" | cut -d, -f1,3 | tr '\n' ' ')"
done
