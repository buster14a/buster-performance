#!/bin/bash
# sq.sh [front args]: the front on the frozen sqlite3.c with the 9700X job's options
C=${C:-/home/user/corpus}
FEATURES=${FEATURES:-/home/user/work/front/features-auto.txt} exec ${FRONT:-/home/user/work/front/front} --predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c "$@"
