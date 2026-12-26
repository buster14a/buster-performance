#!/bin/bash
# Stage counters in one warm process each: jolt's, then buster's, on the same program.
. "$(dirname "$0")/common.sh"
state start > raw/b.host; cp in/x*.* $T/
for n in 1:60 10:20 100:3; do c=${n%:*}; r=${n#*:}
  taskset -c 2 bin/stages $T/x$c.jt $T/js $r > raw/b.jolt.x$c.tsv
  taskset -c 2 bin/buster-wf --perf-stages $r $T/x$c.c $T/ws.o > raw/b.wf.x$c.txt 2>&1
done
state end >> raw/b.host
