#!/bin/bash
# kstat.sh: sqlite3.c at pads 0 and 528, user and kernel cycles and page faults, eight interleaved rounds, each on newly written copies
cd ~/buster-fast-bench/5836-claude; D=$PWD; I=$D/inputs/corpus; H="-nostdinc -isystem $I/headers/usr/lib/clang/23/include -isystem $I/headers/usr/include"
K=/dev/shm/5836/k; mkdir -p /dev/shm/5836/k
for r in 1 2 3 4 5 6 7 8; do for a in base0 main0 head0 base528 head528; do
 cp $D/bin/$a $K/$a
 perf stat -x, -r 12 -e instructions:u,cycles:u,instructions:k,cycles:k,page-faults,task-clock taskset -c 2 $K/$a -DSQLITE_THREADSAFE=0 -w $H -c $I/sqlite/sqlite3.c -o $K/s.o 2>$K/st >/dev/null || echo FAILED $a
 awk -F, -v a=$a '{v[NR]=$1}END{print a,v[1],v[2],v[3],v[4],v[5],v[6]}' $K/st
done; done
