#!/bin/bash
# measure-final.sh: on the 9700X, under the lock in one hold: main's and the branch's compiler.link (main/, branch/)
# baked; sqlite3.c's -c --tape by each (objects compared); perf stat of 10 whole processes each, in turn, five rounds,
# on CPU 2; then perf record of user instructions at 50,000 samples a second (the kernel varies the period, so that a
# deterministic run isn't sampled at the same places each time) over 100 compiles each, and each one's report by symbol.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
cd "$W"
for t in main branch; do
  (cd $t && ./compiler.link bake-tables compiler && chmod +x compiler) || { echo "$t: bake failed"; exit 1; }
  taskset -c 2 $t/compiler -c --tape "${H[@]}" -o /dev/shm/3743-rad-$t.o || { echo "$t: compile failed"; exit 1; }
  echo "$t: $(readelf -p .comment /dev/shm/3743-rad-$t.o | grep -o 'buster[a-z -]*') $(stat -c %s /dev/shm/3743-rad-$t.o) bytes sha256 $(sha256sum < /dev/shm/3743-rad-$t.o | cut -c1-16)"
done
cmp /dev/shm/3743-rad-main.o /dev/shm/3743-rad-branch.o && echo "objects identical"
echo "buddyinfo: $(tail -1 /proc/buddyinfo)"
for round in 1 2 3 4 5; do
  for t in main branch; do
    echo "== round $round $t"
    taskset -c 2 perf stat -x, -r 10 -e task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,page-faults $t/compiler -c --tape "${H[@]}" -o /dev/shm/3743-rad-$t.o 2>&1 | cut -d, -f1,3,4
  done
done
for t in main branch; do
  taskset -c 2 perf record -q -e instructions:u -F 50000 -o /dev/shm/3743-prof-$t.data -- bash -c 'for i in $(seq 100); do "$@"; done' loop $t/compiler -c --tape "${H[@]}" -o /dev/shm/3743-rad-$t.o 2>/dev/null
  echo "== profile $t"
  perf report -i /dev/shm/3743-prof-$t.data --no-children --sort symbol -q --stdio -F period,sample,sym 2>/dev/null | head -400
done
rm -f /dev/shm/3743-rad-*.o /dev/shm/3743-prof-*.data
