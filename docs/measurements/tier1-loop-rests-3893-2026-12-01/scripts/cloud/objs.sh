#!/bin/bash
# objs.sh DIR: speedtest1, sqlite3.c and Lua's objects by build/compiler --tier1 into DIR.
I=/home/user/work/inputs; C=/home/user/buster/build/compiler; D=$1
$C --tier1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$I/sqlite -I$I/st -c -o $D/speedtest1.o $I/st/speedtest1-unity.c || echo "st failed"
$C --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c -o $D/sqlite3.o $I/sqlite/sqlite3.c || echo "sqlite failed"
for f in $I/lua/lua-5.4.8/src/*.c; do b=$(basename $f .c); [ $b = lua ] || [ $b = luac ] && continue; $C --tier1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c -o $D/lua-$b.o $f || echo "$b failed"; done
