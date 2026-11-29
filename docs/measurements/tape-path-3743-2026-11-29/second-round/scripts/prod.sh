#!/bin/bash
# prod.sh TREE: the product's -c of sqlite3.c by the direct path and by the tape path (--tape), whole processes on
# CPU 2 (perf stat, 30 runs each, twice in turn), from one Release build for znver5. Run under the lock.
W=$(cd "$(dirname "$0")" && pwd)
tree=$1
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
cd "$tree"
git log --oneline -1
for round in 1 2; do
  for mode in direct tape; do
    flag=""; [ $mode = tape ] && flag="--tape"
    echo "== round $round: $mode"
    taskset -c 2 perf stat -r 30 -e task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,instructions:k,page-faults build/compiler -c $flag "${H[@]}" -o /dev/shm/3743-prod-$mode.o 2>&1 | grep -E "task-clock|cycles|instructions|branch-misses|page-faults|elapsed" | cut -c1-110
  done
done
for mode in direct tape; do ls -la /dev/shm/3743-prod-$mode.o; readelf -p .comment /dev/shm/3743-prod-$mode.o | tail -1; done
flag="--tape"
echo "== the tape path's stages (--time-stages)"
taskset -c 2 build/compiler -c --tape --time-stages "${H[@]}" -o /dev/shm/3743-prod-tape.o 2>&1 | grep -E "^time-stage|tokens|minor-faults" | cut -c1-160 | head -30
rm -f /dev/shm/3743-prod-direct.o /dev/shm/3743-prod-tape.o
