#!/bin/bash
# buster#3820 G1: every page fault of one empty compile, with its map, by the direct path and the small-unit change.
W=$HOME/buster-fast-bench/3820-claude-g1
T=/tmp/3820-claude-g1
R=$W/results/switch-probe
cd $T/switch-objects
for v in direct new; do
    B=$T/small-tree/build/compiler; [ $v = new ] && B=$T/switch-tree/build/compiler
    for i in 1 2 3; do $B -c $W/empty.c -o f.o; done
    taskset -c 2 perf trace -F all --no-syscalls -o $R/faults.$v.txt -- $B -c $W/empty.c -o f.o
done
