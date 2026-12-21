#!/usr/bin/env bash
# Identical binaries, different files: three fresh copies each of main's and head's p48 driver, counted on sqlite3.c
# (one lock grant per perf stat), to see how much the file's physical pages alone move L1I misses and cycles.
W=$HOME/buster-fast-bench/5669-claude
c=$W/inputs/corpus
D=$W/copies
rm -rf $D && mkdir -p $D
for i in 1 2 3; do
  cp $W/bin/base/buster-wf-cc-p48 $D/base-$i
  cp $W/bin/head/buster-wf-cc-p48 $D/head-$i
done
sync
for arm in $W/bin/base/buster-wf-cc-p48 $W/bin/head/buster-wf-cc-p48 $W/endcold/buster-wf-cc-p48 $D/base-1 $D/head-1 $D/base-2 $D/head-2 $D/base-3 $D/head-3; do
  printf '%s ' "${arm#$W/}"
  $W/lock.sh timeout 120 taskset -c 2 perf stat -x, -r 20 -e L1-icache-load-misses:u,cycles:u $arm -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$c/sqlite $c/sqlite/sqlite3.c -o /dev/shm/5669-cp.o 2>&1 | grep -E "icache|cycles" | cut -d, -f1 | tr '\n' ' '
  echo
done
echo COPIES-DONE
