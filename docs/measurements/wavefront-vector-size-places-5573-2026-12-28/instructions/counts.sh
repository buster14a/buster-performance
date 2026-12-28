#!/bin/bash
# user instructions of main, the first version's successor (head) and the new build, buster-cc and buster-opt
B=$HOME/buster-fast-bench/claude-5573-ins2; I=$HOME/buster-fast-bench/claude-5573-sweep-953a6f2f032fad38/wavefront-inputs; C=$I/corpus; O=/dev/shm/claude-5573-ins; rm -rf $O; mkdir -p $O; cd $O
mapfile -t lua < <(ls $I/lua/src/*.c | grep -v /luac.c)
mapfile -t musl < <( { ls $C/libc/musl/src/*/x86_64/*.c; ls $C/libc/musl/src/*/*.c; } | awk -F/ '!s[$NF]++')
M=$C/libc/musl
for d in cc opt; do for a in main head new5; do for u in lua musl sqlite; do case $u in
  lua) x=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}");;
  musl) x=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include -c "${musl[@]}");;
  sqlite) x=(-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C/sqlite -c $C/sqlite/sqlite3.c);; esac
  f=(); [ $d = opt ] && f=(--wf-opt -O2)
  taskset -c 2 perf stat -x, -r 5 -e instructions:u,branches:u -o $O/s $B/$d.$a "${f[@]}" "${x[@]}" >/dev/null 2>&1; echo "$d $a $u $? $(awk -F, '/:u/{printf "%s ",$1}' $O/s)"
 done; done; done
rm -rf $O
