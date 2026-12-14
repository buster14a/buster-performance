#!/bin/bash
# run2.sh BINARY [harness arguments]: a harness binary on the frozen sqlite3.c with the 9700X job's options.
W=$(cd "$(dirname "$0")" && pwd)
C=${C:-/home/user/work/corpus}
b=$1; shift
FEATURES=${FEATURES:-$W/features.txt} exec "$b" --predefines "$C/provenance/gnu17-pinned-predefines.txt" -isystem "$C/headers/usr/lib/clang/23/include" -isystem "$C/headers/usr/local/include" -isystem "$C/headers/usr/include" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$C/sqlite" "$C/sqlite/sqlite3.c" "$@"
