#!/bin/bash
cd ~/buster-fast-bench/5606-claude || exit 1
for v in base head base head; do
  perf stat -x, -e instructions:u,branches:u,branch-misses:u,cycles:u -r 21 taskset -c 2 ./wf-cc-$v -c -w -Isq sq/sqlite3.c -o /dev/shm/5606-$v.o 2>&1 >/dev/null | sed "s/^/$v,/"
done
rm -f /dev/shm/5606-*.o
