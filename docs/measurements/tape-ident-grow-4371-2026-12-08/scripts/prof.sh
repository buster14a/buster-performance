#!/bin/bash
D=~/buster-fast-bench/4371-claude; cd $D/inputs
for c in before after; do
  echo "== $c"
  perf stat -e cycles:u,instructions:u,branch-misses:u,L1-dcache-load-misses:u,dTLB-load-misses:u -r 5 taskset -c 2 $D/compiler-$c -c -w enum80000.c -o $D/p.o 2>&1 | grep -E "cycles|instr|misses"
  perf record -q -e cycles:u -c 20000 -o $D/p80-$c.data taskset -c 2 $D/compiler-$c -c -w enum80000.c -o $D/p.o >/dev/null 2>&1
  perf report -i $D/p80-$c.data --stdio --no-children --sort sym -F overhead,sample,sym 2>/dev/null | grep -v '^#' | grep -v '^$' | head -14
done
