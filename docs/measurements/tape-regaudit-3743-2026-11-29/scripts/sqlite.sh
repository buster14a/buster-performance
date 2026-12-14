#!/bin/bash
# sqlite.sh NAME [args]: the audit harness on the frozen sqlite3.c with the 9700X job's options.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
name=$1; shift
exec timeout -k 5 300 "$W/bin/regaudit-$name" --features "$W/features.txt" --predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite "$@" $C/sqlite/sqlite3.c
