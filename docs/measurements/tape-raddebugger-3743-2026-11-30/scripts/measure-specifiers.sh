#!/bin/bash
# measure3.sh: on the 9700X, under the lock in one hold: fix's compiler.link baked (base's and head's already are);
# sqlite3.c's -c --tape by each of base, head and fix (objects compared); perf stat of 10 whole processes each, in
# turn, five rounds, on CPU 2; then perf record of user instructions (one sample per 250,007: the kernel's limit is
# 63,300 a second) over 60 compiles each, and each one's per-symbol report.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
cd "$W"
(cd fix && ./compiler.link bake-tables compiler && chmod +x compiler) || { echo "fix: bake failed"; exit 1; }
for t in base head fix; do
  taskset -c 2 $t/compiler -c --tape "${H[@]}" -o /dev/shm/3743-rad-$t.o || { echo "$t: compile failed"; exit 1; }
  echo "$t: $(readelf -p .comment /dev/shm/3743-rad-$t.o | grep -o 'buster[a-z -]*') $(stat -c %s /dev/shm/3743-rad-$t.o) bytes $(sha256sum < /dev/shm/3743-rad-$t.o | cut -c1-16)"
done
cmp /dev/shm/3743-rad-base.o /dev/shm/3743-rad-head.o && cmp /dev/shm/3743-rad-base.o /dev/shm/3743-rad-fix.o && echo "objects identical"
echo "buddyinfo: $(tail -1 /proc/buddyinfo)"
for round in 1 2 3 4 5; do
  for t in base head fix; do
    echo "== round $round $t"
    taskset -c 2 perf stat -x, -r 10 -e task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,page-faults $t/compiler -c --tape "${H[@]}" -o /dev/shm/3743-rad-$t.o 2>&1 | cut -d, -f1,3,4
  done
done
for t in base head fix; do
  taskset -c 2 perf record -q -e instructions:u -c 250007 -o /dev/shm/3743-prof-$t.data -- bash -c 'for i in $(seq 60); do "$@"; done' loop $t/compiler -c --tape "${H[@]}" -o /dev/shm/3743-rad-$t.o 2>/dev/null
  echo "== profile $t"
  perf report -i /dev/shm/3743-prof-$t.data --no-children --sort symbol -q --stdio -F sample,sym 2>/dev/null
done
rm -f /dev/shm/3743-rad-*.o /dev/shm/3743-prof-*.data
