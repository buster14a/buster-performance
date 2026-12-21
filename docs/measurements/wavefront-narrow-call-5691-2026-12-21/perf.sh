#!/usr/bin/env bash
# perf counters, main versus head, sqlite3.c, one lock grant per perf stat. usage: perf.sh PAD
W=$HOME/buster-fast-bench/5669-claude
c=$W/inputs/corpus
pad=$1
for ev in instructions:u,branches:u,branch-misses:u,cycles:u L1-icache-load-misses:u,L1-dcache-load-misses:u,cycles:u,instructions:k; do
for arm in base head base head; do
  echo "== $arm p$pad"
  $W/lock.sh timeout 120 taskset -c 2 perf stat -r 40 -e $ev $W/bin/$arm/buster-wf-cc-p$pad -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$c/sqlite $c/sqlite/sqlite3.c -o /dev/shm/5669-perf.o 2>&1 | grep -E ":u|:k|elapsed"
done
done
