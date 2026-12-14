#!/bin/bash
# measure-cycles-cold.sh: on the 9700X, under the lock in one hold: cold/'s compiler.link baked; sqlite3.c's
# -c --tape by main/ and cold/ (objects compared); forty rounds, each perf stat -r 10 of whole processes, the order
# alternating by round, on CPU 2.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
cd "$W"
(cd cold && ./compiler.link bake-tables compiler && chmod +x compiler) || { echo "cold: bake failed"; exit 1; }
for t in main cold; do
  taskset -c 2 $t/compiler -c --tape "${H[@]}" -o /dev/shm/3743-rad-$t.o || { echo "$t: compile failed"; exit 1; }
  echo "$t: $(readelf -p .comment /dev/shm/3743-rad-$t.o | grep -o 'buster[a-z -]*') $(stat -c %s /dev/shm/3743-rad-$t.o) bytes sha256 $(sha256sum < /dev/shm/3743-rad-$t.o | cut -c1-16)"
done
cmp /dev/shm/3743-rad-main.o /dev/shm/3743-rad-cold.o && echo "objects identical"
echo "buddyinfo: $(tail -1 /proc/buddyinfo)"
for round in $(seq 40); do
  order="main cold"; [ $((round % 2)) -eq 0 ] && order="cold main"
  for t in $order; do
    echo "== round $round $t"
    taskset -c 2 perf stat -x, -r 10 -e task-clock,cycles:u,instructions:u $t/compiler -c --tape "${H[@]}" -o /dev/shm/3743-rad-$t.o 2>&1 | cut -d, -f1,3,4
  done
done
rm -f /dev/shm/3743-rad-*.o
