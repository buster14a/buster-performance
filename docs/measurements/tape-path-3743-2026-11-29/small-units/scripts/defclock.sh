#!/bin/bash
# defclock.sh: the front alone with the finer section clocks (meas/clockpatch.py over buster main's tape sources) on
# sqlite3.c, three processes of 31 compiles; then the same binary's cycles for its ticks. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
"$clang" -march=znver5 -O3 -g -Imeas/src -fwrapv -funsigned-char -fno-strict-aliasing -w -fno-stack-protector -static -DBUSTER_FRONT_CLOCK meas/front_main.c -o bin/front-defclock || exit 1
"$clang" -march=znver5 -O3 -g -Imeas/src -fwrapv -funsigned-char -fno-strict-aliasing -w -fno-stack-protector -static meas/front_main.c -o bin/front-defplain || exit 1
export FEATURES=$W/features.txt
for i in 1 2 3; do
  echo "== process $i"
  taskset -c 2 bin/front-defclock "${H[@]}" --repeat 31 --summary 2>&1 | grep -E '^clock|^enters|^a reading|^status' | tr ')' '\n' | sed 's/^ *//' | cut -c1-150
done
echo "== the clocked binary and the plain one, 31 compiles in a process, 5 processes"
taskset -c 2 perf stat -r 5 -e cycles:u,instructions:u,branch-misses:u bin/front-defclock "${H[@]}" --repeat 31 2>&1 | grep -E 'cycles:u|instructions:u|branch-misses|elapsed' | cut -c1-70
taskset -c 2 perf stat -r 5 -e cycles:u,instructions:u,branch-misses:u bin/front-defplain "${H[@]}" --repeat 31 2>&1 | grep -E 'cycles:u|instructions:u|branch-misses|elapsed' | cut -c1-70
