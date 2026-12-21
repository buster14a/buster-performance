#!/usr/bin/env bash
# Is the exit of a process sampled by a per-task profile? Compare with a profile of the whole CPU (run under the lock).
set -uo pipefail
W=$HOME/buster-fast-bench/5673-claude
. "$W/corp.sh"; OUT=/dev/shm/5673/sqlite; mkdir -p "$OUT"; args_for sqlite; cd "$RUNDIR"
CC=$W/bin/buster-wf-cc; export CC
D=/dev/shm/5673/probe; mkdir -p $D
perf record -q -e cycles -c 20003 --kernel-callchains -g -o $D/task.data -- taskset -c 2 bash -c 'for i in 1 2 3 4 5 6 7 8 9 10; do "$CC" "$@"; done' _ "${ARGS[@]}"
perf record -q -a -C 2 -e cycles -c 20003 --kernel-callchains -g -o $D/cpu.data -- taskset -c 2 bash -c 'for i in 1 2 3 4 5 6 7 8 9 10; do "$CC" "$@"; done' _ "${ARGS[@]}"
for k in task cpu; do
  perf script -i $D/$k.data -F comm,ip,sym 2>/dev/null > $D/$k.txt
  echo "$k: samples $(grep -c '^[^ \t]' $D/$k.txt) do_exit-chains $(grep -c ' do_exit' $D/$k.txt) exit_mmap $(grep -c ' exit_mmap' $D/$k.txt) "
  grep '^[^ \t]' $D/$k.txt | awk '{print $1}' | sort | uniq -c | sort -rn | head -8
done
EV=cycles:u,cycles:k,instructions:u,instructions:k
taskset -c 2 perf stat -x, -e $EV -- bash -c 'for i in 1 2 3 4 5 6 7 8 9 10; do "$CC" "$@"; done' _ "${ARGS[@]}" 2>&1 | cut -d, -f1,3
perf stat -a -C 2 -x, -e $EV -- taskset -c 2 bash -c 'for i in 1 2 3 4 5 6 7 8 9 10; do "$CC" "$@"; done' _ "${ARGS[@]}" 2>&1 | cut -d, -f1,3
rm -rf $D
