#!/bin/bash
# build-progs.sh ARM DRIVER: speedtest1 and Lua from DRIVER -O2, linked with 0, 16, 32 and 48 bytes in front of the code.
set -eu
a=$1; drv=$2; B=/home/user/w/bench2; o=$B/prog-build/$a; mkdir -p "$o"; I=/home/user/w/inputs/corpus/sqlite; L=/home/user/w/inputs/lua/src
sq=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$I")
"$drv" -O2 -w "${sq[@]}" -c $I/sqlite3.c -o "$o/sqlite3.o"; "$drv" -O2 -w "${sq[@]}" -c $B/speedtest1.c -o "$o/speedtest1.o"
for f in $L/*.c; do n=$(basename $f .c); [ $n = luac ] || "$drv" -O2 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX '-Dluai_makeseed(L)=0x5eedu' -c $f -o "$o/lua_$n.o"; done
for p in 0 16 32 48; do
    printf '.section .text\n.p2align 4\n.skip %d, 0xcc\n.section .note.GNU-stack,"",@progbits\n' $p > "$o/pad.s"; clang -c "$o/pad.s" -o "$o/pad.o"
    clang "$o/pad.o" "$o/sqlite3.o" "$o/speedtest1.o" -o $B/${SHIP:-ship}/prog/$a.st.$p -lm
    clang "$o/pad.o" "$o"/lua_*.o -o $B/${SHIP:-ship}/prog/$a.lua.$p -lm -ldl
done
echo "$a: $(size "$o/sqlite3.o" | awk 'NR==2{print $1}') bytes of sqlite3.o, $(cat "$o"/lua_*.o | wc -c) of Lua"
