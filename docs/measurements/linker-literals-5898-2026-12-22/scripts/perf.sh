#!/bin/bash
# Default links on one lane by main's build and the head's, under perf: instructions and cycles, then by function.
D=~/buster-fast-bench/5898-claude; cd $D; R=results-perf; rm -rf $R; mkdir -p $R /dev/shm/pf5898
for i in synthcpp_g buster_self; do
  row=$(grep -m1 "^base-16" results/$i-a/1t.list); IFS=$'\t' read -ra a <<< "$row"
  args=("${a[@]:4}"); for k in "${!args[@]}"; do case "${args[$k]}" in @*) args[$k]=/dev/shm/pf5898/out;; esac; done
  for b in base-16 head-16 base-48 head-48; do
    taskset -c 2 perf stat -x, -r 4 -e instructions:u,cycles:u,branch-misses:u,page-faults,L1-dcache-load-misses:u ./$b "${args[@]}" > /dev/null 2> $R/stat-$i-$b.txt
    taskset -c 2 perf record -q -e cycles:u -c 200003 -o /dev/shm/pf5898/p.data -- ./$b "${args[@]}" > /dev/null 2>&1
    perf report -i /dev/shm/pf5898/p.data --stdio --no-children -F period,symbol 2>/dev/null | grep -v "^#" | grep -v '^$' | head -25 > $R/func-$i-$b.txt
  done
done
rm -rf /dev/shm/pf5898
