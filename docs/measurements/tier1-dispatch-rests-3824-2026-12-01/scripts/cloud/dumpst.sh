#!/bin/bash
# dumpst.sh COMPILER OUT.dump [BITS]: sqlite3VdbeExec's allocation dump from compiling speedtest1 with --tier1 -c.
I=$PWD/inputs; out=$(readlink -f "$2"); cc=$(readlink -f "$1"); rm -f "$out"
d=$(mktemp -d); cp $I/st/speedtest1-unity.c $d/
(cd $d && BUSTER_X3824=${3:-0} BUSTER_TIER1_DUMP_BLOCKS=3500 BUSTER_TIER1_DUMP_FILE=$out BUSTER_TIER1_DUMP_HINTS=1 $cc --tier1 -fno-asynchronous-unwind-tables -c \
    -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$I/sqlite -I$I/st -o st.o speedtest1-unity.c)
rm -rf $d
