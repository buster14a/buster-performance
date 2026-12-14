#!/bin/bash
# webstat.sh COMPILER BITS [WEB]: slot web statistics while compiling speedtest1 with --tier1 -c
I=$PWD/inputs; cc=$(readlink -f "$1"); d=$(mktemp -d); cp $I/st/speedtest1-unity.c $d/
export BUSTER_X3824=$2 BUSTER_X3824_WEBSTAT=1
[ -n "$3" ] && export BUSTER_X3824_WEB=$3
(cd $d && $cc --tier1 -fno-asynchronous-unwind-tables -c \
    -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$I/sqlite -I$I/st -o st.o speedtest1-unity.c 2>&1 | grep WEBSTAT)
rm -rf $d
