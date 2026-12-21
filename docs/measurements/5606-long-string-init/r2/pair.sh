#!/bin/bash
cd ~/buster-fast-bench/5606-claude/r2 || exit 1
Q=../sq
./wf-cc-base --version >/dev/null 2>&1
./wf-cc-base -c -w -I$Q $Q/sqlite3.c -o /dev/shm/5606r2-base.o || exit 1
./wf-cc-head -c -w -I$Q $Q/sqlite3.c -o /dev/shm/5606r2-head.o || exit 1
cmp /dev/shm/5606r2-base.o /dev/shm/5606r2-head.o && echo "objects identical"
../wf_bench --reps 31 --bytes $(stat -c %s $Q/sqlite3.c) --raw pair.raw --pair -- base ./wf-cc-base -c -w -I$Q $Q/sqlite3.c -o /dev/shm/5606r2-a.o ::: head ./wf-cc-head -c -w -I$Q $Q/sqlite3.c -o /dev/shm/5606r2-b.o
echo "pair exit $?"
for v in base head base head; do
  perf stat -x, -e instructions:u,branches:u,branch-misses:u,cycles:u -r 21 taskset -c 2 ./wf-cc-$v -c -w -I$Q $Q/sqlite3.c -o /dev/shm/5606r2-$v.o 2>&1 >/dev/null | sed "s/^/$v,/"
done
rm -f /dev/shm/5606r2-*.o
