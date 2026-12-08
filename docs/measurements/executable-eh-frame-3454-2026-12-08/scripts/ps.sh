#!/bin/bash
# ps.sh NAME SHAPE FDES REPEATS: where the loads that a store couldn't forward to are (ls_bad_status2.stli_other), in
# one row of the unwind shapes by compiler-NAMEd on CPU 2: counters, then samples of the event by address with their
# functions and lines. Into pe/NAME-SHAPE-FDES.{stat,stli}.
cd ~/buster-fast-bench/3453-claude-epic/eh || exit 1
name=$1; shape=$2; fdes=$3; repeats=$4
export EXCLUSIVE_OWNER=claude-epic-3454 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
mkdir -p pe; o=pe/$name-$shape-$fdes
~/buster-fast-bench/exclusive.sh timeout -k 5 120 perf stat -x, -o $o.stat -e cycles:u,instructions:u,ex_ret_ops:u,ls_bad_status2.stli_other:u,ex_ret_brn_misp:u,de_no_dispatch_per_slot.backend_stalls:u \
    env BUSTER_BENCHMARK_FRAMES=$shape,$fdes,$repeats taskset -c 2 ./compiler-${name}d benchmark-executable --only unwind > $o.out 2>&1
~/buster-fast-bench/exclusive.sh timeout -k 5 120 perf record -q -e ls_bad_status2.stli_other:u -c 5003 -o $o.sdata \
    env BUSTER_BENCHMARK_FRAMES=$shape,$fdes,$repeats taskset -c 2 ./compiler-${name}d benchmark-executable --only unwind > /dev/null 2>&1
perf script -i $o.sdata -F ip 2>/dev/null | awk '{print $1}' | sort | uniq -c | sort -rn | head -24 > $o.sips
: > $o.stli
while read n ip; do
    where=$(addr2line -e compiler-${name}d -f -i 0x$ip 2>/dev/null | paste -sd' ' | sed 's|/home/[^ ]*/src/buster/compiler/||g')
    echo "$n $ip $where" >> $o.stli
done < $o.sips
for ip in $(head -6 $o.sips | awk '{print $2}'); do
    echo "== $ip" >> $o.stli
    objdump -d --no-show-raw-insn --start-address=$((0x$ip - 48)) --stop-address=$((0x$ip + 24)) compiler-${name}d 2>/dev/null | grep "^ " >> $o.stli
done
rm -f $o.sdata
echo "$name $shape $fdes stli done" >> pe/log
