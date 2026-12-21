#!/bin/bash
set -u
D=~/buster-fast-bench/5576-claude
B=$D/bin
export EXCLUSIVE_OWNER=claude-5576 EXCLUSIVE_TITLE="buster#5576 placement sweep (small unit)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5756
args=()
for n in 0 4096 12288 20480 36864; do
  for x in base head; do
    $B/pads/$x-p$n -c -w $B/prefetch.c -o /dev/shm/5576-c.o || { echo "check $x-p$n failed"; exit 1; }
    [ ${#args[@]} -gt 0 ] && args+=(:::)
    args+=($x-p$n $B/pads/$x-p$n -c -w $B/prefetch.c -o /dev/shm/5576-p-$x-$n.o)
  done
done
~/buster-fast-bench/exclusive.sh $B/wf_bench --reps 61 --bytes 1000 --raw $D/sweep.raw --pair -- "${args[@]}" > $D/sweep.out 2>&1
echo "sweep status $?" >> $D/status4.txt
