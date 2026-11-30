#!/bin/bash
# measure.sh: on the 9700X, under the lock in one hold: base's and head's compiler.link baked into compilers, sqlite3.c's
# -c --tape by each (objects compared), then perf stat of 10 whole processes each, in turn, five rounds, on CPU 2.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
cd "$W"
for t in base head; do
  (cd $t && ./compiler.link bake-tables compiler && chmod +x compiler) || { echo "$t: bake failed"; exit 1; }
  taskset -c 2 $t/compiler -c --tape "${H[@]}" -o /dev/shm/3743-rad-$t.o || { echo "$t: compile failed"; exit 1; }
  readelf -p .comment /dev/shm/3743-rad-$t.o | grep -o 'buster[a-z -]*'
done
cmp /dev/shm/3743-rad-base.o /dev/shm/3743-rad-head.o && echo "objects identical: $(stat -c %s /dev/shm/3743-rad-base.o) bytes"
echo "buddyinfo: $(tail -1 /proc/buddyinfo)"
for round in 1 2 3 4 5; do
  for t in base head; do
    echo "== round $round $t"
    taskset -c 2 perf stat -x, -r 10 -e task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,page-faults $t/compiler -c --tape "${H[@]}" -o /dev/shm/3743-rad-$t.o 2>&1 | cut -d, -f1,3,4
  done
done
rm -f /dev/shm/3743-rad-base.o /dev/shm/3743-rad-head.o
