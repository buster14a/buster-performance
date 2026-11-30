#!/bin/bash
# nothp.sh NAME...: each build's compile of sqlite3.c as it is and with huge pages off for the process (bin/nothp),
# 30 whole processes each on CPU 2, twice in turn. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
export FEATURES=$W/features.txt
tail -1 /proc/buddyinfo
for round in 1 2; do
  for name in "$@"; do
    for way in asis nothp; do
      pre=; [ $way = nothp ] && pre=bin/nothp
      echo "== $name, $way, round $round"
      taskset -c 2 perf stat -r 30 -e task-clock,cycles:u,cycles:k,page-faults $pre bin/tape-$name "${H[@]}" -o /dev/shm/3743-int-$name.o 2>&1 | grep -E 'cycles:u|cycles:k|page-faults|elapsed' | cut -c1-100
      rm -f /dev/shm/3743-int-$name.o
    done
  done
done
tail -1 /proc/buddyinfo
