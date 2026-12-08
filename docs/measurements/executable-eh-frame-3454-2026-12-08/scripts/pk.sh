#!/bin/bash
# pk.sh NAME SHAPE FDES REPEATS: IBS op samples of one row of the unwind shapes by compiler-NAMEd on CPU 2, under the
# lock; per instruction address its loads sampled, those a store forwarded to and those whose forward was cancelled,
# a few of the cancelled ones' data addresses, the function and the line; by the cancelled. Into pe/NAME-SHAPE-FDES.stc.
cd ~/buster-fast-bench/3453-claude-epic/eh || exit 1
name=$1; shape=$2; fdes=$3; repeats=$4
export EXCLUSIVE_OWNER=claude-epic-3454 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
mkdir -p pe; o=pe/$name-$shape-$fdes
~/buster-fast-bench/exclusive.sh timeout -k 5 120 perf record -q -R -d -o $o.stc.data -e ibs_op/cnt_ctl=1/ -c 5003 \
    env BUSTER_BENCHMARK_FRAMES=$shape,$fdes,$repeats taskset -c 2 ./compiler-${name}d benchmark-executable --only unwind > /dev/null 2> $o.stc.err
perf script -D -i $o.stc.data 2>/dev/null | grep -m 3 -A 12 "^IbsOpRip" > $o.stc.sample
perf script -D -i $o.stc.data 2>/dev/null | python3 pk.py > $o.stc.raw
awk '{print $1}' $o.stc.raw | llvm-addr2line -f -i -e compiler-${name}d | paste -sd' ' | sed 's/ \([0-9a-f]*\)$/\n\1/' > /dev/null
awk '{print $1}' $o.stc.raw | llvm-addr2line -f -e compiler-${name}d | paste - - | sed 's|/home/[^ ]*/src/buster/compiler/||' > $o.stc.where
paste $o.stc.raw $o.stc.where | sort -k4,4nr | head -50 > $o.stc
for ip in $(head -8 $o.stc | awk '{print $1}'); do
    echo "== $ip" >> $o.stc
    objdump -d --no-show-raw-insn --start-address=$((0x$ip - 40)) --stop-address=$((0x$ip + 16)) compiler-${name}d 2>/dev/null | grep "^ " | tail -9 >> $o.stc
done
rm -f $o.stc.data $o.stc.raw $o.stc.where
echo "$name $shape $fdes stc done" >> pe/log
