#!/bin/bash
# run-local.sh NAME [REPEAT]: sqlite3.c by local/direct-NAME, the stages' medians and counters.
W=$(cd "$(dirname "$0")" && pwd)
C=/scratch/corpus
export FEATURES=$W/features.txt
taskset -c 2 "$W/local/direct-$1" --predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c --repeat ${2:-31} --summary --counters -o /scratch/bp/local/out-$1.o 2>&1 | grep -v "^exclusive\|^load\|PSR" | cut -c1-230
sha256sum /scratch/bp/local/out-$1.o | cut -c1-16
