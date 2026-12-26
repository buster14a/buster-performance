#!/bin/bash
# run.sh: each probe by clang (reference), gcc, ftlc -O3 and buster at -O0 and -O2: ok, REFUSED, LINK or WRONG.
S=/tmp/claude-0/s/848372609276/scratchpad; cd $S/probe; B=$S/buster-build
while IFS=$'\t' read -r n f; do
  row="$n"; clang -w $f -lm $n.c -o ref -lm 2>ref.log; ref=$(timeout 10 ./ref 2>/dev/null); rs=$?; [ -s ref.log ] && ! [ -x ref ] && rs=X
  if ! clang -w $f $n.c -o ref -lm 2>/dev/null; then gcc-14 -w $f $n.c -o ref -lm 2>/dev/null && ref=$(timeout 10 ./ref 2>/dev/null) && rs=gcc || rs=noref; else rs=clang; fi
  g="${f//-march=native/-march=sapphirerapids}"
  a=REFUSED; $S/bin/ftlc -w -O3 $f $n.c -o p.ftlc 2>$n.ftlc.log && { o=$(timeout 10 ./p.ftlc 2>/dev/null); [ "$o" = "$ref" ] && a=ok || a="WRONG($o)"; }
  row="$row|$rs|$a"
  for d in "buster-wf-cc" "buster-wf-opt -O2"; do a=REFUSED; if $B/$d $f -c $n.c -o p.o 2>$n.${d%% *}.log; then a=LINK; clang p.o -o p.b -lm -pthread 2>>$n.${d%% *}.log && { o=$(timeout 10 ./p.b 2>/dev/null); [ "$o" = "$ref" ] && a=ok || a="WRONG($o)"; }; fi; row="$row|$a"; done
  echo "$row"
done < list.txt
