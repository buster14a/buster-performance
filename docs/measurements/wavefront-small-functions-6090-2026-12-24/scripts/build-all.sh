#!/bin/bash
# build-all.sh SHIP ARM DRIVER: radlink, radbin, speedtest1 and Lua from DRIVER -O2 with 0 and 16 bytes in front of the code, and their sizes.
set -eu
ship=$1; a=$2; drv=$3; B=/home/user/w/bench2; o=$B/prog-build/$ship-$a; mkdir -p "$o" $B/$ship/prog
I=/home/user/w/inputs/corpus/sqlite; L=/home/user/w/inputs/lua/src; sq=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$I")
rad=(-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
(cd /home/user/w/inputs/raddebugger/build && "$drv" -O2 "${rad[@]}" ../src/linker/lnk.c -o "$o/link.o" & cd /home/user/w/inputs/raddebugger/build && "$drv" -O2 "${rad[@]}" ../src/radbin/radbin_main.c -o "$o/rad.o"; wait)
"$drv" -O2 -w "${sq[@]}" -c $I/sqlite3.c -o "$o/sqlite3.o"; "$drv" -O2 -w "${sq[@]}" -c $B/speedtest1.c -o "$o/speedtest1.o"
for f in $L/*.c; do n=$(basename $f .c); [ $n = luac ] || "$drv" -O2 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX '-Dluai_makeseed(L)=0x5eedu' -c $f -o "$o/lua_$n.o"; done
[ -e $B/blake/done ] || { mkdir -p $B/blake; (cd $B/blake && for s in $(find /home/user/w/inputs/raddebugger/src -name "blake3*unix.S"); do clang -c $s; done; touch done); }
for p in 0 16; do
    printf '.section .text\n.p2align 4\n.skip %d, 0xcc\n.section .note.GNU-stack,"",@progbits\n' $p > "$o/pad.s"; clang -c "$o/pad.s" -o "$o/pad.o"; P=$B/$ship/prog/$a
    clang "$o/pad.o" "$o/link.o" $B/blake/blake3*unix.o -o $P.link.$p -lpthread -lm -lrt -ldl; clang "$o/pad.o" "$o/rad.o" -o $P.rad.$p -lpthread -lm -lrt -ldl
    clang "$o/pad.o" "$o/sqlite3.o" "$o/speedtest1.o" -o $P.st.$p -lm; clang "$o/pad.o" "$o"/lua_*.o -o $P.lua.$p -lm -ldl
done
text() { size -A "$@" | awk '$1 ~ /^\.text/ {s+=$2} END {printf "%10d", s}'; }
printf '%-8s lnk %s radbin %s sqlite3 %s lua %s\n' $a "$(text $o/link.o)" "$(text $o/rad.o)" "$(text $o/sqlite3.o)" "$(text $o/lua_*.o)"
