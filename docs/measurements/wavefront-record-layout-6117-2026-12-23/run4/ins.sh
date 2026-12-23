#!/bin/bash
# ins.sh BIN...: user instructions on Lua, sqlite3.c, shell.c and musl
cd ~/buster-fast-bench/6189b-claude; D=$PWD; I=$D/inputs/corpus; O=/dev/shm/6189b-ins; mkdir -p $O; cd $O
H="-nostdinc -isystem $I/headers/usr/lib/clang/23/include -isystem $I/headers/usr/include"; m=$I/libc/musl
Mi="-I$m/arch/x86_64 -I$m/arch/generic -I$I/musl-generated/obj/src/internal -I$m/src/include -I$m/src/internal -I$I/musl-generated/obj/include -I$m/include"
Mu=$(LC_ALL=C; { ls $I/libc/musl/src/*/x86_64/*.c; ls $I/libc/musl/src/*/*.c; } | awk -F/ '!s[$NF]++' | tr "\n" " ")
for b in "$@"; do
 for l in lua sqlite musl; do case $l in
 lua) a="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -w $H -c $(ls $D/inputs/lua/src/*.c | grep -v /luac.c | tr '\n' ' ')";;
 sqlite) a="-DSQLITE_THREADSAFE=0 -w $H -c $I/sqlite/sqlite3.c -o s.o";;
 musl) a="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $Mi -c $Mu";; esac
 echo "$b $l $(taskset -c 2 perf stat -r 3 -x, -e instructions:u $D/ins/$b $a 2>&1 | grep instr | cut -d, -f1)"; done; done
