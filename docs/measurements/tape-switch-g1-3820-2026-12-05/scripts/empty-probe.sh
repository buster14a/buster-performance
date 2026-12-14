#!/bin/bash
# buster#3820 G1: the empty unit's syscalls and faults, the direct path against the tape path (one lock hold, untimed).
set -uo pipefail
B=/tmp/3820-claude-g1/tree/build/compiler
W=$HOME/buster-fast-bench/3820-claude-g1
P=$W/results/empty-probe
mkdir -p $P
cd /tmp/3820-claude-g1
mkdir -p probe && cd probe
: > empty.c
strace -f -o $P/direct.strace $B -c empty.c -o d.o
strace -f -o $P/tape.strace $B --tape -c empty.c -o t.o
for mode in direct tape; do
  args=""; [ $mode = tape ] && args="--tape"
  for i in $(seq 1 200); do echo "$B $args -c $PWD/empty.c -o $PWD/$mode.o"; done > $P/$mode.list
  taskset -c 2 perf stat -x, -e page-faults,minor-faults,major-faults,cycles:u,cycles:k,instructions:u -o $P/$mode.faults $W/runlist -C $PWD -s $P/$mode.status $P/$mode.list
done
cat /sys/kernel/mm/transparent_hugepage/enabled /sys/kernel/mm/transparent_hugepage/defrag > $P/thp.txt
echo probe-done
