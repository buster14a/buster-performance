#!/bin/bash
# build_rt.sh DRIVER OUTDIR : compile and link radbin, speedtest1, lua with DRIVER
set -u
S=/tmp/claude-0/s/634105549498/scratchpad
D=$1; O=$2; mkdir -p $O
R=$S/wf-inputs/raddebugger; mkdir -p $R/build
RD=(-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem $(clang -print-resource-dir)/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
[ -f $S/b3_sse2.o ] || for n in sse2 sse41 avx2 avx512; do clang -c $R/src/third_party/blake3/blake3_${n}_x86-64_unix.S -o $S/b3_$n.o; done
LUA="lapi lauxlib lbaselib lcode lcorolib lctype ldblib ldebug ldo ldump lfunc lgc linit liolib llex lmathlib lmem loadlib lobject lopcodes loslib lparser lstate lstring lstrlib ltable ltablib ltm lua lundump lutf8lib lvm lzio"
SQ=$S/wf-inputs/corpus/sqlite
( cd $R/build && $D -c -w -mcx16 "${RD[@]}" ../src/radbin/radbin_main.c -o $O/radbin.o && clang -no-pie -Wl,--start-group $O/radbin.o $S/b3_*.o -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o $O/radbin ) &
( $D -c -w -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_RTREE -I$SQ $SQ/sqlite3.c -o $O/sqlite3.o ) &
( mkdir -p $O/lua; for u in $LUA; do $D -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $S/wf-inputs/lua/src/$u.c -o $O/lua/$u.o || echo FAIL $u; done; clang -no-pie $O/lua/*.o -o $O/luabin -lm -ldl ) &
wait
ls -la $O
