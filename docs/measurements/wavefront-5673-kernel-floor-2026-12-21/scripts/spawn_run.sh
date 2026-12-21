#!/usr/bin/env bash
# Process floors on CPU 2 (run under the lock): a program that only exits, and the compiler on `int x;`.
set -euo pipefail
W=$HOME/buster-fast-bench/5673-claude
OUT=/dev/shm/5673/intx; mkdir -p "$OUT" "$W/res/spawn"; . "$W/corp.sh"; args_for intx
EV=cycles:u,cycles:k,instructions:u,instructions:k,page-faults
cd "$W/res/spawn"
"$W/bin/buster-wf-cc" "${ARGS[@]}"
# the child alone, from its exec to its exit
taskset -c 2 perf stat -x, -r 2000 -e $EV -o exit0_child.csv -- "$W/bin/exit0"
taskset -c 2 perf stat -x, -r 2000 -e $EV -o true_child.csv -- /usr/bin/true
taskset -c 2 perf stat -x, -r 2000 -e $EV -o intx_child.csv -- "$W/bin/buster-wf-cc" "${ARGS[@]}"
# launcher and children: 2000 spawns a run
taskset -c 2 perf stat -x, -r 5 -e $EV -o exit0_spawn2000.csv -- "$W/bin/spawnn" 2000 "$W/bin/exit0"
taskset -c 2 perf stat -x, -r 5 -e $EV -o true_spawn2000.csv -- "$W/bin/spawnn" 2000 /usr/bin/true
taskset -c 2 perf stat -x, -r 5 -e $EV -o intx_spawn2000.csv -- "$W/bin/spawnn" 2000 "$W/bin/buster-wf-cc" "${ARGS[@]}"
taskset -c 2 perf stat -x, -r 5 -e $EV -o spawnn0.csv -- "$W/bin/spawnn" 0 "$W/bin/exit0"
head -20 *.csv
