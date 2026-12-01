#!/usr/bin/env bash
# Profile RAD's units (and the assets file) by one compiler: counters, a per-symbol cycle profile, system calls.
# Usage: bp-profile.sh COMPILER OUTDIR [UNIT...]   (run under exclusive.sh)
set -uo pipefail
compiler=$(realpath -- "$1")
out=$(realpath -m -- "$2")
shift 2
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
mkdir -p "$out"
source "$kit/options.sh"
cd "$kit/raddebugger/build"
export BUSTER_SCAFFOLD_IGNORE='(-W'
units=("$@")
if [[ ${#units[@]} -eq 0 ]]; then units=("${rad_units[@]}"); fi
{ ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; cat /proc/loadavg; } > "$out/host-before.txt"
for unit in "${units[@]}"; do
    name=$(basename "$unit")
    args=("${rad_flags[@]}" "../src/$unit.c" -o "/dev/shm/3743-claude-rad-$name.o")
    # warm
    taskset -c 2 "$compiler" "${args[@]}" || echo "$name: FAILED"
    LC_ALL=C readelf -p .comment "/dev/shm/3743-claude-rad-$name.o" | grep -o 'buster.*' > "$out/$name.producer"
    taskset -c 2 perf stat -x, -r 15 -e cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults,task-clock -o "$out/$name.stat" "$compiler" "${args[@]}"
    runs=40; if [[ $name == raddbg_main ]]; then runs=8; fi
    : > "$out/$name.report"
    rm -f /dev/shm/3743-claude-rad-perf.data
    for i in $(seq 1 "$runs"); do
        taskset -c 2 perf record -q -e cycles:u -c 100003 -o "/dev/shm/3743-claude-rad-perf-$i.data" "$compiler" "${args[@]}" 2>/dev/null
    done
    for i in $(seq 1 "$runs"); do
        perf report -i "/dev/shm/3743-claude-rad-perf-$i.data" --no-children --sort symbol -q --stdio -F sample,sym 2>/dev/null
    done | awk '{n=$1; $1=""; s[$0]+=n; t+=n} END {for (k in s) printf "%8d %6.2f%% %s\n", s[k], 100*s[k]/t, k; printf "%8d total\n", t}' | sort -rn > "$out/$name.report"
    rm -f /dev/shm/3743-claude-rad-perf-*.data
    strace -f -c -o "$out/$name.strace" "$compiler" "${args[@]}" 2>/dev/null
    "$compiler" "${args[@]}" --time-stages > "$out/$name.stages" 2>&1
    rm -f "/dev/shm/3743-claude-rad-$name.o"
    echo "$name done"
done
{ ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; cat /proc/loadavg; } > "$out/host-after.txt"
