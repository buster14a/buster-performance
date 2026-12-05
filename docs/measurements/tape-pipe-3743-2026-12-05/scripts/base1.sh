#!/bin/bash
# base1.sh COMPILER [CPU] [RUNS]: sqlite3.c by the tape path, whole processes on one CPU.
set -u
C=$1; cpu=${2:-2}; runs=${3:-30}
S=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd $S
opts="--tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c"
echo "== $(date -u +%FT%TZ) $C cpu $cpu"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -4
for i in 1 2 3; do taskset -c $cpu $C $opts -o /dev/shm/fable-a.o; done
readelf -p .comment /dev/shm/fable-a.o | grep -i buster; sha256sum /dev/shm/fable-a.o; ls -l /dev/shm/fable-a.o
for round in 1 2; do
taskset -c $cpu perf stat -x, -e cycles:u,cycles:k,instructions:u,branch-misses:u,task-clock,page-faults -r $runs $C $opts -o /dev/shm/fable-a.o 2>&1
done
rm -f /dev/shm/fable-a.o
cat /proc/loadavg
