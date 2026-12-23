#!/bin/bash
# run.sh SQLITE3.C OUT: four arms (main, both fixes, main again) in a new random order each round, 25 rounds at each of four placements.
src=$1; out=$2; t=/dev/shm/pragma-ab.$$; mkdir $t; trap 'rm -r $t' EXIT; : > $out
for p in 0 16 32 48; do
    cp wtmain-$p $t/main; cp wt6100-$p $t/fix6100; cp wt6124-$p $t/fix6124; cp wtmain-$p $t/again
    for a in main fix6100 fix6124 again; do taskset -c 2 $t/$a --wf-opt -O2 -c $src -o $t/warm.$a.o || exit 1; done
    for r in $(seq 25); do for a in $(shuf -e main fix6100 fix6124 again); do
        taskset -c 2 perf stat -x, -o $t/stat -e cycles:u,instructions:u,branch-misses:u $t/$a --wf-opt -O2 -c $src -o $t/$a.o || { echo "failed $a"; exit 1; }
        echo "$p $r $a $(grep :u $t/stat | cut -d, -f1 | tr '\n' ' ')" >> $out
    done; cmp $t/main.o $t/fix6100.o; cmp $t/main.o $t/fix6124.o; rm $t/*.o; done
done
echo complete >> $out
