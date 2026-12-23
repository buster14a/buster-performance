#!/bin/bash
# corpus-same.sh CORPUS LUA OUT DRIVER REFERENCE: SQLite, Lua and musl with both drivers at -O2 --opt-report: status, object, the functions that take -O0's code
C=$1; L=$2; O=$3; a=$4; b=$5; export C L O a b LC_ALL=C; mkdir -p $O
MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include"
one() { set -- $1; s=$1; f=$2; shift 2; n=$(echo $f | tr / _); rm -f $O/$n.[ab].o
  $a -O2 --opt-report "$@" -c $f -o $O/$n.a.o > $O/$n.a.log 2>&1; ra=$?; $b -O2 --opt-report "$@" -c $f -o $O/$n.b.o > $O/$n.b.log 2>&1; rb=$?
  na=$(grep -c "takes -O0" $O/$n.a.log); nb=$(grep -c "takes -O0" $O/$n.b.log); r=same; cmp -s $O/$n.a.o $O/$n.b.o || r=differs; [ $ra = $rb ] || r="status $ra/$rb"; [ $ra = 0 ] || [ $ra != $rb ] || r="both refuse"
  echo -e "$s\t$r\t$na\t$nb\t$(basename $f)"; rm -f $O/$n.[ab].o; }
export -f one
{ echo "sqlite $C/sqlite/sqlite3.c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C/sqlite"
  for f in $L/src/*.c; do [ $(basename $f) = luac.c ] || echo "lua $f -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"; done
  for d in $C/libc/musl/src/*/; do for f in $d*.c; do b0=$(basename $f .c); [ -e "$f" ] && ! ls $d/x86_64/$b0.[csS] > /dev/null 2>&1 && echo "musl $f $MF"; done; for f in $d/x86_64/*.c; do [ -e "$f" ] && echo "musl $f $MF"; done; done
} | xargs -P 4 -d '\n' -I{} bash -c 'one "$1"' _ {} > $O.tsv
awk -F'\t' '{n[$1" "$2]++; a[$1]+=$3; b[$1]+=$4} END {for(k in n) print n[k], k; for(k in a) print k, "functions with -O0 code:", a[k], "and", b[k]}' $O.tsv | sort
grep -v "	same	" $O.tsv | grep -v "both refuse" | head -20
