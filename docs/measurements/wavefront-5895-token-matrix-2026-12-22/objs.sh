#!/bin/bash
# every corpus unit, main against head: identical objects
S=/tmp/claude-0/s/004906390430/scratchpad; I=$S/gates/inputs; C=$I/corpus; M=$C/libc/musl; O=$S/obj; rm -rf $O; mkdir -p $O/main $O/head
f="-DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_FTS5 -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_GEOPOLY -DSQLITE_ENABLE_MATH_FUNCTIONS -DSQLITE_ENABLE_EXPLAIN_COMMENTS"
m="-std=c99 -nostdinc -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
{ for x in sqlite3 shell; do echo "$x.0 -I$C/sqlite $C/sqlite/$x.c"; echo "$x.14 $f -I$C/sqlite $C/sqlite/$x.c"; done
  for x in $(find $I/lua -name '*.c'); do echo "lua_$(basename $x) -DLUA_USE_LINUX $x"; done
  for x in $(find $I/c-testsuite -name '*.c'); do echo "ct_$(basename $x) $x"; done
  (cd $M && find src -name '*.c') | while read x; do echo "musl_${x//\//_} $m $M/$x"; done; } > $O/list
one(){ n=$1; shift; r=; for a in main head; do $S/$a/buster-wf-cc -c -w "$@" -o $O/$a/$n.o > $O/$a/$n.txt 2>&1; r="$r $?"; done
  if [ -e $O/main/$n.o ] && cmp -s $O/main/$n.o $O/head/$n.o; then echo same; elif [ ! -e $O/main/$n.o ] && [ ! -e $O/head/$n.o ] && cmp -s $O/main/$n.txt $O/head/$n.txt; then echo "both refuse"; else echo "DIFF $n$r"; fi; }
export -f one; export S O; xargs -a $O/list -P 4 -L 1 bash -c 'one "$@"' _ | sort | uniq -c
