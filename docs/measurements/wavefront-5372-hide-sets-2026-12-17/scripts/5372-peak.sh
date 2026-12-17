#!/bin/sh
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; K=~/buster-fast-bench/4961-fable52/corpora
P=/dev/shm/5372-peak-cc
SQ="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION"
MI="-I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include"
peak() { "$@" -o /dev/null 2>&1 | grep HSPEAK | tail -1 | cut -d" " -f2; }
echo "sqlite3 $(peak $P -w -I$C/sqlite $SQ -c $C/sqlite/sqlite3.c)"
echo "shell $(peak $P -w -I$C/sqlite $SQ -c $C/sqlite/shell.c)"
m=0; for x in $K/lua-src/*.c; do v=$(peak $P -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $x); [ -n "$v" ] && [ "$v" -gt $m ] && m=$v; done; echo "lua max $m"
m=0; for x in $K/ctest/*.c; do v=$(peak $P -w -c $x); [ -n "$v" ] && [ "$v" -gt $m ] && m=$v; done; echo "ctest max $m"
m=0; mf=; for x in $(find $C/libc/musl/src -name "*.c"); do v=$(peak $P -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $MI -c $x); [ -n "$v" ] && [ "$v" -gt $m ] && { m=$v; mf=$x; }; done; echo "musl max $m $mf"
