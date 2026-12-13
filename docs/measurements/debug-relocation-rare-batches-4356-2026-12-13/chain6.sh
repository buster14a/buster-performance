#!/bin/bash
# chain6.sh: main and the third form (change3b.patch) with gate.c's GATE_CELL, then perf stat of one cell at a time
# (the pass path: pattern 10 at 4 and 64 relocations, pattern 0 at 2), each run under the lock on CPU 2.
cd ~/buster-fast-bench/4356-claude || exit 1
./mk.sh main6
./mk.sh vec6 change3b.patch
export EXCLUSIVE_OWNER=claude-4356 EXCLUSIVE_TITLE='GitHub issue #4356: debug relocation batches' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4356
mkdir -p p6
for cell in 4,10 64,10 2,0 1,10; do
    for v in main6 vec6 main6 vec6; do
        GATE_CELL=$cell BUSTER_DEBUG_GATE=1 ~/buster-fast-bench/exclusive.sh timeout -k 5 300 perf stat -i -x, -e cycles:u,instructions:u,branches:u,branch-misses:u,ls_stlf:u -o p6/$v-$cell.$RANDOM.csv taskset -c 2 ./compiler-$v test-foreign > p6/$v-$cell.out 2>&1
    done
done
echo done > chain6.status
