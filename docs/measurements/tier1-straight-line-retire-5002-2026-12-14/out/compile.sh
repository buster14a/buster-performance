#!/bin/bash
C=$1; sqlite=$2; o=$3
for i in $(seq 1 15); do
  for arm in main nochain; do
    if [ $arm = nochain ]; then export BUSTER_TIER1_NO_CHAIN=1; else unset BUSTER_TIER1_NO_CHAIN; fi
    r=$(taskset -c 2 perf stat -x, -e cycles:u,instructions:u,task-clock -- $C --tier1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE --lanes 1 -c $sqlite/sqlite3.c -o $o/sqlite3-$arm.o 2>&1 >/dev/null | awk -F, '{printf "%s\t", $1}')
    printf 'compile\t%s\t%s\t%s\n' $i $arm "$r"
  done
done
