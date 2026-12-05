#!/bin/bash
# buster#3820 G1 (2026-12-05): an empty unit's system calls and page faults by each path, `perf trace -s` over 100
# empty compiles each through runlist on CPU 2: the direct path (-c), the tape path (--tape -c) and the tape path with
# the heap probe's variant 2 (BUSTER_PROBE_TAPE_HEAP=2: a main file under 64 KB gives its heap base pages and a first
# identifier table of 2,048 slots), all by heap-probe.sh's probe build of c84011a1. Each holds the lock on its own.
set -uo pipefail
W=$HOME/buster-fast-bench/3820-claude-g1
T=/tmp/3820-claude-g1
R=$W/results/empty-syscalls
B=$T/probe-tree/build/compiler
LOCK=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=3820-claude-g1 EXCLUSIVE_TITLE="buster#3820 G1: an empty unit's system calls by each path" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3820
mkdir -p $R $T/syscall-objects
for i in $(seq 1 100); do echo "$B -c $W/empty.c -o empty.o"; done > $R/direct.list
for i in $(seq 1 100); do echo "$B --tape -c $W/empty.c -o empty.o"; done > $R/tape.list
for v in direct tape0 tape2; do
    list=$R/tape.list; knob=${v#tape}
    [ $v = direct ] && { list=$R/direct.list; knob=0; }
    BUSTER_PROBE_TAPE_HEAP=$knob $LOCK timeout -k 5 120 taskset -c 2 perf trace -s -F all -o $R/$v.trace \
        $W/runlist -C $T/syscall-objects -s $R/$v.status $list > /dev/null 2> $R/$v.log
done
echo empty-syscalls-done
