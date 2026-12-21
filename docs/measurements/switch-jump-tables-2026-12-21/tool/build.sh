#!/bin/bash
# build.sh WFCC OUT: speedtest1, lua and radbin with every unit compiled by WFCC (as the #5744 record's study did).
set -eu
CC=$1
O=$2
S=/tmp/claude-0/s/409828030363/scratchpad
I=$S/wf-inputs
mkdir -p "$O"
SQ="-w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$I/corpus/sqlite"
"$CC" -c $SQ "$I/corpus/sqlite/sqlite3.c" -o "$O/sqlite3.o"
"$CC" -c $SQ "$S/ab/src/speedtest1.c" -o "$O/speedtest1.o"
clang -no-pie "$O/sqlite3.o" "$O/speedtest1.o" -o "$O/speedtest1" -lm -ldl
LUA="lapi lauxlib lbaselib lcode lcorolib lctype ldblib ldebug ldo ldump lfunc lgc linit liolib llex lmathlib lmem loadlib lobject lopcodes loslib lparser lstate lstring lstrlib ltable ltablib ltm lua lundump lutf8lib lvm lzio"
for u in $LUA
do
    "$CC" -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX "$I/lua/src/$u.c" -o "$O/$u.o"
done
clang -no-pie $(for u in $LUA; do echo "$O/$u.o"; done) -o "$O/lua" -lm -ldl
(cd "$I/raddebugger/build" && "$CC" -c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -I../src -I../local ../src/radbin/radbin_main.c -o "$O/radbin.o")
for b in sse2 sse41 avx2 avx512
do
    [ -f "$S/ab/b3_$b.o" ] || clang -c "$I/raddebugger/src/third_party/blake3/blake3_${b}_x86-64_unix.S" -o "$S/ab/b3_$b.o"
done
clang -no-pie -Wl,--start-group "$O/radbin.o" "$S"/ab/b3_sse2.o "$S"/ab/b3_sse41.o "$S"/ab/b3_avx2.o "$S"/ab/b3_avx512.o -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o "$O/radbin"
size "$O/speedtest1" "$O/lua" "$O/radbin"
