#!/bin/bash
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
cd "$W"
for round in 1 2; do
  for n in base head $(ls variants | sed 's/\.patch$//'); do
    echo "== round $round $n -g"
    taskset -c 2 perf stat -x, -r 5 -e instructions:u,cycles:u,branch-misses:u bin/$n -c -g --tape "${H[@]}" -o /dev/shm/3743-variant.o 2>&1 | cut -d, -f1,3,4
  done
done
rm -f /dev/shm/3743-variant.o
