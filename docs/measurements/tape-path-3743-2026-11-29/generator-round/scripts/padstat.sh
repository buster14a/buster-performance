#!/bin/bash
# padstat.sh PAD NAME...: each build at one placement (bin/tape-NAME-pPAD, made by sweep.sh): 20 whole processes on
# CPU 2 with counters. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
export FEATURES=$W/features.txt
pad=$1; shift
for round in 1 2; do
  for name in "$@"; do
    echo "== $name pad $pad round $round"
    taskset -c 2 perf stat -r 20 -e cycles:u,instructions:u,branch-misses:u bin/tape-$name-p$pad "${H[@]}" -o /dev/shm/3743-int-$name.o 2>&1 | grep -E "cycles:u|instructions:u|branch-misses" | cut -c1-60
    rm -f /dev/shm/3743-int-$name.o
  done
done
