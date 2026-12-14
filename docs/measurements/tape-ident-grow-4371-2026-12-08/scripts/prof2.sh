#!/bin/bash
D=~/buster-fast-bench/4371-claude; cd $D/inputs
for c in before after; do
  echo "== $c"
  for e in cycles:u branch-misses:u instructions:u; do
    perf record -q -e $e -c 2000 -o $D/q-$c.data taskset -c 2 $D/compiler-$c -c -w enum80000.c -o $D/p.o >/dev/null 2>&1
    echo "-- $e"; perf report -i $D/q-$c.data --stdio --no-children --sort sym -F overhead,sample,sym 2>/dev/null | grep -v '^#' | grep -v '^$' | sort -k2 -n -r | head -7
  done
done
