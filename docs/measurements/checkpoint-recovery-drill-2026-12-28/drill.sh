#!/bin/bash
# drill.sh CC FIRST LAST OUT: each value fixture X.c + X_main.c, X built by CC against clang's; one TSV row a pair
cc=$1 first=$2 last=$3 out=$4 v=src/samples/compiler/values w=$(mktemp -d); n=0
for m in $v/*_main.c; do
  x=${m%_main.c}.c; [ -f "$x" ] || continue; n=$((n+1)); [ $n -ge $first ] && [ $n -le $last ] || continue
  r=equal
  "$cc" -c $x -o $w/b.o 2>/dev/null || r=refused
  if [ $r = equal ]; then
    clang -w -O0 $m $w/b.o -o $w/b -lm 2>/dev/null && clang -w -O0 $m $x -o $w/c -lm 2>/dev/null || r=unlinked
    [ $r = equal ] && { timeout 10 $w/b > $w/bo 2>&1; echo $? >> $w/bo; timeout 10 $w/c > $w/co 2>&1; echo $? >> $w/co; cmp -s $w/bo $w/co || r=differs; }
  fi
  printf '%d\t%s\t%s\n' $n "$(basename $x)" $r >> $out
done; rm -rf $w
