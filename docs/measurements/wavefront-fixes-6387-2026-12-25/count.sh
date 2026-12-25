#!/bin/bash
# count.sh DIR NAME...: exact counts of the wavefront compilers DIR/NAME on three corpora (buster#6387)
D=$1; shift
W=~/buster-fast-bench/claude-6318-sweep-3f977afc2e50c72e/wavefront-inputs; C=$W/corpus
O=$(mktemp -d /dev/shm/claude-6318.XXXXXX); cd $O || exit 1
LUA=$(ls $W/lua/src/*.c | grep -v "/luac.c$")
for corpus in sqlite3 shell lua33 musl; do
  case $corpus in
    sqlite3) A="-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C/sqlite $C/sqlite/sqlite3.c -o $O/a.o";;
    shell) A="-w -c -I$C/sqlite $C/sqlite/shell.c -o $O/a.o";;
    lua33) A="-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $LUA";;
    musl) A="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c $(ls $C/libc/musl/src/string/*.c $C/libc/musl/src/stdio/*.c)";;
  esac
  for b in "$@"; do
    taskset -c 3 perf stat -x, -r ${R:-15} -e instructions:u,branches:u,branch-misses:u,cycles:u,cycles:k $D/$b $A 2>&1 >/dev/null | awk -F, -v c=$corpus -v b=$b '{v[NR]=$1} END {printf "%-8s %-28s ins %.0f br %.0f miss %.0f cyc %.0f kern %.0f\n", c, b, v[1], v[2], v[3], v[4], v[5]}'
  done
done
rm -r $O
