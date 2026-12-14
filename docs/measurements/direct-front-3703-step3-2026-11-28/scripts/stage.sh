#!/bin/bash
# stage.sh OUT TURNS NAME...: the front's and the generator's stages of -c sqlite3.c by the harness, 31 compiles in a
# process on CPU 2 with each stage's counters (user mode), each NAME in turn, TURNS times, each run under the lock.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$C/sqlite/sqlite3.c
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $S)
export FEATURES=$W/features.txt
out=$1; turns=$2; shift 2
mkdir -p "$W/results"
for turn in $(seq 1 "$turns"); do
  for name in "$@"; do
    "$W/lock.sh" "stage counters, $name" taskset -c 2 "$W/bin/direct-$name" "${H[@]}" --repeat 31 --summary --counters -o /dev/shm/3703-front${STAGE_TAG:-}-$name.o > "$W/results/$out-$name-$turn.out" 2>&1
    sha256sum /dev/shm/3703-front${STAGE_TAG:-}-$name.o >> "$W/results/$out-$name-$turn.out"
  done
done
for name in "$@"; do rm -f /dev/shm/3703-front${STAGE_TAG:-}-$name.o; done
touch "$W/results/$out.done"
