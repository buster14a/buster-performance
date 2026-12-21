#!/bin/bash
B=~/buster-fast-bench/5576-claude/bin
for r in 1 2 3; do for x in base2 head2; do
  perf stat -x, -e instructions:u,instructions:k,cycles:u,page-faults,branch-misses -r 50 taskset -c 2 $B/wf-cc-$x -c -w $B/prefetch.c -o /dev/shm/5576-st-$x.o 2>&1 >/dev/null | awk -F, -v x=$x '{printf "%s %s %s\n", x, $3, $1}'
done; done
