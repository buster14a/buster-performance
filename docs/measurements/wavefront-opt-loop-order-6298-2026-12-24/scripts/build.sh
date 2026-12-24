#!/bin/bash
# build.sh ARM DRIVER...: speedtest1, Lua and radbin compiled by DRIVER, linked with 0, 16, 32 and 48 bytes in front of the code.
set -eu
cd "$(dirname "$0")"; a=$1; shift; P=$PWD; o=$P/build/$a; mkdir -p "$o" out; I=/tmp/wf-inputs
sq=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$I/corpus/sqlite")
"$@" -w "${sq[@]}" -c $I/corpus/sqlite/sqlite3.c -o "$o/sqlite3.o"; "$@" -w "${sq[@]}" -c speedtest1.c -o "$o/speedtest1.o"
for f in $I/lua/src/*.c; do n=$(basename $f .c); [ $n = luac ] || "$@" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX '-Dluai_makeseed(L)=0x5eedu' -c $f -o "$o/lua_$n.o"; done
mkdir -p $I/raddebugger/build; R=$I/raddebugger
(cd $R/build && "$@" -c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include ../src/radbin/radbin_main.c -o "$o/rad.o")
(cd $o && for s in $(find $R/src -name "blake3*unix.S"); do clang -c $s; done)
for p in 0 16 32 48; do
    printf '.section .text\n.p2align 4\n.skip %d, 0xcc\n.section .note.GNU-stack,"",@progbits\n' $p > "$o/pad.s"; clang -c "$o/pad.s" -o "$o/pad.o"
    clang "$o/pad.o" "$o/sqlite3.o" "$o/speedtest1.o" -o out/$a.st.$p -lm
    clang "$o/pad.o" "$o"/lua_*.o -o out/$a.lua.$p -lm -ldl
    clang "$o/pad.o" "$o/rad.o" $o/blake3*unix.o -o out/$a.rad.$p -lpthread -lm -lrt -ldl
done
echo "$a: $(size "$o/sqlite3.o" "$o/rad.o" "$o/lua_lvm.o" | awk 'NR>1{printf "%s ", $1}')"
