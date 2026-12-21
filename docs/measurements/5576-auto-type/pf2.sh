#!/bin/bash
B=~/buster-fast-bench/5576-claude/bin
D=~/buster-fast-bench/5576-claude
for x in base2 head2; do
  perf record -q -e page-faults:u -c 1 -d -o $D/pf-$x.data taskset -c 2 $B/wf-cc-$x -c -w $B/prefetch.c -o /dev/shm/5576-pf-$x.o
  perf report -i $D/pf-$x.data --stdio --sort sym,dso -F overhead,sym 2>/dev/null | grep -v "^#" | grep -v "^$" > $D/pf-$x.sym
  perf script -i $D/pf-$x.data -F ip,sym,addr 2>/dev/null > $D/pf-$x.addr
done
