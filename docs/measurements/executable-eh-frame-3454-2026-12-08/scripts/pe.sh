#!/bin/bash
# pe.sh NAME SHAPE FDES REPEATS SYMBOL...: counters, then cycle samples, of one row of the unwind shapes by
# compiler-NAMEd on CPU 2, a hold of the lock each; then, outside the lock, the samples by symbol and each SYMBOL's
# annotated instructions. Into pe/NAME-SHAPE-FDES.{stat,out,syms,SYMBOL.ann}.
cd ~/buster-fast-bench/3453-claude-epic/eh || exit 1
name=$1; shape=$2; fdes=$3; repeats=$4; shift 4
export EXCLUSIVE_OWNER=claude-epic-3454 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
mkdir -p pe; o=pe/$name-$shape-$fdes
~/buster-fast-bench/exclusive.sh timeout -k 5 120 perf stat -x, -o $o.stat -e cycles:u,instructions:u,ex_ret_ops:u,ls_bad_status2.stli_other:u,ex_ret_brn_misp:u,de_no_dispatch_per_slot.backend_stalls:u \
    env BUSTER_BENCHMARK_FRAMES=$shape,$fdes,$repeats taskset -c 2 ./compiler-${name}d benchmark-executable --only unwind > $o.out 2>&1
~/buster-fast-bench/exclusive.sh timeout -k 5 120 perf record -q -e cycles:u -c 20011 -o $o.data \
    env BUSTER_BENCHMARK_FRAMES=$shape,$fdes,$repeats taskset -c 2 ./compiler-${name}d benchmark-executable --only unwind > /dev/null 2>&1
perf report -i $o.data --stdio --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -15 > $o.syms
for symbol in "$@"; do
    timeout 300 perf annotate -i $o.data --stdio -s $symbol 2>/dev/null > $o.$symbol.ann
done
rm -f $o.data
echo "$name $shape $fdes done" >> pe/log
