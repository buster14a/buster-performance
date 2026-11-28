#!/bin/bash
# annot.sh NAME SYMBOL...: per-instruction cycle samples of SYMBOLs in tree NAME's harness on sqlite3.c (31 compiles,
# CPU 2, user mode, under the lock): results/annot-NAME-SYMBOL.txt.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$C/sqlite/sqlite3.c
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $S)
export FEATURES=$W/features.txt
name=$1; shift
"$W/lock.sh" "profile by instruction, $name" perf record -q -e cycles:u -c 10007 -o /dev/shm/3703-front-$name.perf taskset -c 2 "$W/bin/direct-$name" "${H[@]}" --repeat 61 --summary -o /dev/shm/3703-front-$name.o > "$W/results/annot-$name.log" 2>&1
for symbol in "$@"; do
  perf annotate -i /dev/shm/3703-front-$name.perf --stdio --no-source -s "$symbol" 2>/dev/null | grep -E "^ +[0-9]+\.[0-9]+ +:|^ +: +[0-9a-f]+:" > "$W/results/annot-$name-$symbol.txt"
done
rm -f /dev/shm/3703-front-$name.perf /dev/shm/3703-front-$name.o
touch "$W/results/annot-$name.done"
