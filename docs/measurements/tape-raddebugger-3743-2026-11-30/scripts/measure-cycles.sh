#!/bin/bash
# measure-cycles.sh: on the 9700X, under the lock in one hold, the baked main/ and branch/ compilers (measure-final.sh's):
# twelve rounds, each perf stat -r 20 of whole processes of sqlite3.c's -c --tape, the order alternating by round, on
# CPU 2.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
cd "$W"
echo "buddyinfo: $(tail -1 /proc/buddyinfo)"
for round in 1 2 3 4 5 6 7 8 9 10 11 12; do
  order="main branch"; [ $((round % 2)) -eq 0 ] && order="branch main"
  for t in $order; do
    echo "== round $round $t"
    taskset -c 2 perf stat -x, -r 20 -e task-clock,cycles:u,instructions:u $t/compiler -c --tape "${H[@]}" -o /dev/shm/3743-rad-$t.o 2>&1 | cut -d, -f1,3,4
  done
done
rm -f /dev/shm/3743-rad-*.o
