#!/bin/bash
# stat.sh NAME...: for each build, 30 whole processes (the harness alone, CPU 2) and 31 compiles in a process with
# counters; no profile. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
export FEATURES=$W/features.txt
for round in 1 2; do
  for name in "$@"; do
    echo "== $name, round $round"
    taskset -c 2 perf stat -r 30 -e task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,page-faults bin/tape-$name "${H[@]}" -o /dev/shm/3743-int-$name.o 2>&1 | grep -E "cycles:u|instructions:u|branch-misses|cycles:k|page-faults|elapsed" | cut -c1-100
    ./run.sh $name --repeat 31 --summary --counters -o /dev/shm/3743-int-$name.o 2>&1 | grep -E "median-ms|codegen" | cut -c1-230
    rm -f /dev/shm/3743-int-$name.o
  done
done
