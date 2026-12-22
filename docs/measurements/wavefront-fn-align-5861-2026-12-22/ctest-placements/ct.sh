#!/bin/bash
# c-testsuite, base against head at eight .text placements, eight fresh copies of each executable, 61 rounds (buster#5861)
D=$HOME/buster-fast-bench/5861-claude/exact; I=$D/../inputs; O=/dev/shm/5861-claude; rm -rf $O; mkdir -p $O/w $O/c; cd $O/w; ulimit -s 65536
f=($(find $I/c-testsuite/tests/single-exec -maxdepth 1 -name '*.c' | LC_ALL=C sort)); echo "units ${#f[@]} load $(cat /proc/loadavg)"
for p in 0 16 32 48 64 80 96 112; do echo "== pad $p"
 $D/bin/wf_bench --cpu 2 --reps 61 --repeat 2 --sibling-max 2 -C $O/w --copies 8 --copy-dir $O/c --raw $D/ct-$p.raw --pair -- base $D/bin/cc-base-$p -w -c "${f[@]}" ::: head $D/bin/cc-head-$p -w -c "${f[@]}" || echo "wf_bench exit $?"
done; echo "load $(cat /proc/loadavg)"; rm -rf $O
