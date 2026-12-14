#!/bin/bash
# SMT yield of the tape compile on one physical core (core 3: CPUs 3 and 11).
set -u
C=${C:-/home/david/buster-fast-bench/tape-throughput-h7dyuqPz/repo/build/compiler}
S=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd $S
opts="--tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c"
echo "== before"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -5
for i in 1 2 3; do taskset -c 3 $C $opts -o /dev/shm/fable-a.o; done
readelf -p .comment /dev/shm/fable-a.o | grep -i buster
for round in 1 2; do
echo "== solo cpu3 round $round"
taskset -c 3 perf stat -x, -e cycles:u,cycles:k,instructions:u,branch-misses:u,task-clock -r 30 $C $opts -o /dev/shm/fable-a.o 2>&1
echo "== duo: cpu11 busy with the same compile, cpu3 measured, round $round"
( while true; do taskset -c 11 $C $opts -o /dev/shm/fable-b.o; done ) &
bg=$!
sleep 0.3
taskset -c 3 perf stat -x, -e cycles:u,cycles:k,instructions:u,branch-misses:u,task-clock -r 30 $C $opts -o /dev/shm/fable-a.o 2>&1
kill $bg; wait $bg 2>/dev/null
sleep 0.2
done
echo "== after"; cat /proc/loadavg
rm -f /dev/shm/fable-a.o /dev/shm/fable-b.o
