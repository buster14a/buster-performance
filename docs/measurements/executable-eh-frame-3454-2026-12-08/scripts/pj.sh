#!/bin/bash
# pj.sh NAME SHAPE FDES REPEATS: IBS op samples of one row of the unwind shapes by compiler-NAMEd on CPU 2, under the
# lock; per instruction address the samples, the cycles from tag to completion summed (the op's own wait) and from
# completion to retirement (its wait for older ops), the function and the line; by own wait. Into pe/NAME-SHAPE-FDES.ibs.
cd ~/buster-fast-bench/3453-claude-epic/eh || exit 1
name=$1; shape=$2; fdes=$3; repeats=$4
export EXCLUSIVE_OWNER=claude-epic-3454 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
mkdir -p pe; o=pe/$name-$shape-$fdes
~/buster-fast-bench/exclusive.sh timeout -k 5 120 perf record -q -R -d -o $o.ibs.data -e ibs_op/cnt_ctl=1/ -c 5003 \
    env BUSTER_BENCHMARK_FRAMES=$shape,$fdes,$repeats taskset -c 2 ./compiler-${name}d benchmark-executable --only unwind > /dev/null 2> $o.ibs.err
perf script -D -i $o.ibs.data 2>/dev/null | python3 pj.py > $o.ibs.raw
awk '{print $1}' $o.ibs.raw | llvm-addr2line -f -e compiler-${name}d | paste - - > $o.ibs.where
paste $o.ibs.raw $o.ibs.where | sort -k3,3nr | head -60 > $o.ibs
rm -f $o.ibs.data $o.ibs.raw $o.ibs.where
echo "$name $shape $fdes ibs done" >> pe/log
