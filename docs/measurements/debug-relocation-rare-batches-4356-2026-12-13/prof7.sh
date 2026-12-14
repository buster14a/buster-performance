#!/bin/bash
# prof7.sh: perf record of one gate cell (1 relocation, pattern 10) for main6 and vec6, each under the lock on CPU 2,
# then the batch function's annotation by cycles.
cd ~/buster-fast-bench/4356-claude || exit 1
export EXCLUSIVE_OWNER=claude-4356 EXCLUSIVE_TITLE='GitHub issue #4356: debug relocation batches' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4356
mkdir -p p7
for v in main6 vec6; do
    GATE_CELL=1,10 BUSTER_DEBUG_GATE=1 ~/buster-fast-bench/exclusive.sh timeout -k 5 300 perf record -i -e cycles:u -c 20011 -o p7/$v.data taskset -c 2 ./compiler-$v test-foreign > p7/$v.out 2>&1
    perf report -i p7/$v.data --stdio --sort symbol 2>/dev/null > p7/$v.report.txt
    perf annotate -i p7/$v.data --stdio -s foreign_debug_check_mixed_batch 2>/dev/null > p7/$v.mixed.txt
    perf annotate -i p7/$v.data --stdio -s foreign_debug_check_vector_range 2>/dev/null > p7/$v.range.txt
done
echo done > prof7.status
