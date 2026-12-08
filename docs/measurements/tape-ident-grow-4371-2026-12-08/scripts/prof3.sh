#!/bin/bash
D=~/buster-fast-bench/4371-claude; cd $D/inputs
for f in enum80000 enum160000; do for c in before fix; do
  for e in cycles:u instructions:u branch-misses:u; do
    perf record -q -e $e -c 20000 -o $D/r.data -- taskset -c 2 bash -c "for i in \$(seq 20); do $D/compiler-$c -c -w $f.c -o $D/p.o; done" >/dev/null 2>&1
    echo "== $f $c $e total $(perf report -i $D/r.data --stdio --no-children 2>/dev/null | grep -m1 'Event count' )"
    perf report -i $D/r.data --stdio --no-children --comm compiler-$c --sort sym -F overhead,sample,sym 2>/dev/null | grep -v '^#' | grep -v '^$' | head -12
  done
done; done
