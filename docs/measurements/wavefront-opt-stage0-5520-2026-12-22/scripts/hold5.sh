#!/bin/bash
# hold5.sh: one hold: the fixed cost of each driver on a tiny file
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; W=/dev/shm/5520t; mkdir -p $W; o=out/tiny.txt; echo "# $(date -u +%FT%TZ) load $(cut -d" " -f1-3 /proc/loadavg)" >> $o
for r in $(seq 60); do for u in empty one; do for d in "cc ./wf-cc" "opt ./wf-opt -O2"; do set -- $d; l=$1; shift
  perf stat -x, -e cycles:u,cycles:k,page-faults,task-clock -o $W/st taskset -c 2 "$@" -w -c $u.c -o $W/a.o; echo "$u $l $? $(grep -E "cycles|faults|task" $W/st | cut -d, -f1 | tr "\n" " ")" >> $o; done; done; done; rm -r $W
