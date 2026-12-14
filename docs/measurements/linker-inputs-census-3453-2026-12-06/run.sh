#!/bin/bash
# run.sh DIR: the census's links by the patched compiler, each one's counters in a new DIR/NAME.bin.
O=$1; mkdir "$O" || exit 1
S=/tmp/claude-0/s/577682875840/scratchpad
cd $S/ref || exit 1
Q=/home/user/corpus/ci/sqlite; U=/home/user/corpus/lua/lua-5.4.8/src
SQ="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -I$Q $Q/sqlite3.c $Q/shell.c"; LU="$(ls $U/*.c | grep -v '/luac.c$' | tr '\n' ' ')"
C=/home/user/work/next/build/compiler
run() { n=$1; shift; BUSTER_IMPORT_CENSUS=$O/$n.bin $C "$@" -o $S/ic-out 2>/dev/null; echo "== $n ($?)"; python3 /home/user/work/import-census/read.py $O/$n.bin | tee $O/$n.txt; }
run hello-dynamic hello.c; run hello-static -static hello.c; run hello-static-pie -static-pie hello.c; run sqlite-dynamic $SQ -lm; run sqlite-static -static $SQ -lm
run lua-dynamic $LU -lm -ldl; run lua-static -static $LU -lm; run lua-shared -shared -fPIC $LU
