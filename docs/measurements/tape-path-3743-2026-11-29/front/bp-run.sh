#!/bin/bash
# run.sh NAME [front args]: the front on the frozen sqlite3.c with the 9700X job's options, on CPU 2; WRAP is a
# command put before the front (perf stat ...), so that it counts the front alone
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
name=$1; shift
FEATURES=$W/features.txt exec taskset -c 2 $WRAP "$W/bin/front-$name" --predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c "$@"
