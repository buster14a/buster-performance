#!/bin/bash
# names.sh DRIVER CORPUS LUA OUT: the names census over SQLite, Lua and musl
drv=$1; C=$2; L=$3; O=$4; export WF_CENSUS_LIST=1
one() { local set=$1 src=$2; shift 2; local id=$(echo "$src" | tr '/' '_'); WF_CENSUS_UNIT=$(basename $src) WF_CENSUS_TYPES=$O/$set.$id.tsv timeout 100 $drv -O2 "$@" -c $src -o $O/obj/$set.$id.o > $O/obj/$set.$id.log 2>&1; echo "$set $? $src"; }
export -f one; export drv C L O
MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include"
{ echo "sqlite $C/sqlite/sqlite3.c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C/sqlite"
  for f in $L/src/*.c; do [ $(basename $f) = luac.c ] || echo "lua $f -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"; done
  for d in $C/libc/musl/src/*/; do for f in $d*.c; do b=$(basename $f .c); [ -e "$f" ] && ! ls $d/x86_64/$b.[csS] > /dev/null 2>&1 && echo "musl $f $MF"; done; for f in $d/x86_64/*.c; do [ -e "$f" ] && echo "musl $f $MF"; done; done
} > $O/units.txt
xargs -P 4 -a $O/units.txt -d '\n' -I{} bash -c 'one $1' _ {} > $O/status.txt
