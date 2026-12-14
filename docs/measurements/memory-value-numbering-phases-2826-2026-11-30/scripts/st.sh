#!/bin/bash
# usage: st.sh COMPILER OUT.o [extra args...] ; compiles speedtest1's unit by --tier1 with given extra args
C=$1; O=$2; shift 2
exec "$C" --tier1 --lanes 1 -fno-asynchronous-unwind-tables "$@" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I/home/user/corpus/sqlite -I/home/user/inputs -c /home/user/inputs/speedtest1-unity.c -o "$O"
