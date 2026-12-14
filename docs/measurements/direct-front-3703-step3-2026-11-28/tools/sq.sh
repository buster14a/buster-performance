#!/bin/sh
# sq.sh: sqlite3.c by head and base through the product's driver; objects and bail logs compared.
C=/scratch/corpus
cd /scratch/t
./dbg.sh $C/sqlite/sqlite3.c --predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite "$@"
