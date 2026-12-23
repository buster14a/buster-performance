#!/bin/bash
# objs.sh DRIVER OUT: the optimizer's objects of SQLite, its shell, Lua, RAD's five programs and musl's x86-64 units
D=$1; O=$2; S=/tmp/claude-0/s/230743374866/scratchpad; I=$S/wf-inputs; C=$I/corpus
rm -rf "$O"; mkdir -p "$O"/{sqlite,lua,rad,musl}
sq=(-w -nostdinc -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/include -D__NO_INLINE__ -I$C/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION=1)
f=0
( for l in 1 2; do "$D" -O$l --opt-strict "${sq[@]}" -c $C/sqlite/sqlite3.c -o "$O/sqlite/sqlite3-O$l.o" || echo FAIL sqlite O$l; done
  "$D" -O2 -march=x86-64-v3 --opt-strict "${sq[@]}" -c $C/sqlite/sqlite3.c -o "$O/sqlite/sqlite3-v3.o" || echo FAIL sqlite v3
  "$D" -O2 -march=x86-64-v4 --opt-strict "${sq[@]}" -c $C/sqlite/sqlite3.c -o "$O/sqlite/sqlite3-v4.o" || echo FAIL sqlite v4 ) &
( for u in $I/lua/src/*.c; do n=$(basename $u .c); [ $n = luac ] && continue; "$D" -O2 --opt-strict -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $u -o "$O/lua/$n.o" || echo FAIL lua $n; done ) &
( cd $I/raddebugger && mkdir -p build && cd build && R=$(clang -print-resource-dir)
  rf=(-w -O2 --opt-strict -c -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem $R/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
  for u in raddbg/raddbg_main radbin/radbin_main raddbg_server/raddbg_server_main linker/lnk metagen/metagen_main; do "$D" "${rf[@]}" ../src/$u.c -o "$O/rad/$(basename $u).o" || echo FAIL rad $u; done ) &
( M=$C/libc/musl; mf=(-w -O2 --opt-report -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include)
  for u in $M/src/*/*.c $M/src/*/x86_64/*.c; do n=$(echo ${u#$M/src/} | tr / _); "$D" "${mf[@]}" -c $u -o "$O/musl/${n%.c}.o" 2>/dev/null || echo FAIL musl $u; done ) &
wait
