#!/bin/bash
# prof.sh NAME [EVENT]: a by-function profile of 31 compiles of sqlite3.c by the harness of tree NAME on CPU 2, user
# mode, under the lock: results/prof-NAME-EVENT.txt.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$C/sqlite/sqlite3.c
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $S)
export FEATURES=$W/features.txt
name=$1; event=${2:-cycles}
mkdir -p "$W/results"
"$W/lock.sh" "profile, $name" perf record -q -e $event:u -c ${PERIOD:-20011} -o /dev/shm/3703-front-$name.perf taskset -c 2 "$W/bin/direct-$name" "${H[@]}" --repeat 31 --summary -o /dev/shm/3703-front-$name.o > "$W/results/prof-$name-$event.log" 2>&1
perf report -i /dev/shm/3703-front-$name.perf --stdio --no-children --percent-limit 0.4 2>/dev/null | grep -v "^#" | grep -v "^$" > "$W/results/prof-$name-$event.txt"
rm -f /dev/shm/3703-front-$name.perf /dev/shm/3703-front-$name.o
head -45 "$W/results/prof-$name-$event.txt"
