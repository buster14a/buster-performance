#!/bin/bash
# prof.sh NAME: cycles by symbol and the top symbols' instructions, for benchmark-executable --only unwind by bin/NAME.
set -u
name=$1
cd ~/buster-fast-bench/4477-claude
mkdir -p prof
export EXCLUSIVE_OWNER=claude-4477 EXCLUSIVE_TITLE="GitHub issue #4477" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4477
timeout 900 ~/buster-fast-bench/exclusive.sh perf record -q -e cycles:u -o prof/$name.data -- taskset -c 2 bin/$name benchmark-executable --only unwind ${BENCH_ARGS:-} > prof/$name.out 2>&1
perf report -i prof/$name.data --sort sym --stdio 2> /dev/null > prof/$name.syms
for s in executable_eh_frame executable_cie_indexable executable_benchmark_frames; do
    perf annotate -i prof/$name.data --stdio -s $s 2> /dev/null > prof/$name.$s.ann
done
head -20 prof/$name.syms | grep -v "^#" | grep -v "^$"
