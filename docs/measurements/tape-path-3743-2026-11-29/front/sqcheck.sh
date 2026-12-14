#!/bin/bash
# sqcheck.sh [oracle options]: the oracle on the frozen sqlite3.c (or shell.c with SRC=shell.c) with the 9700X job's options
C=${C:-/home/user/corpus}
exec python3 /home/user/work/front/oracle.py check "$@" -- --predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/${SRC:-sqlite3.c}
