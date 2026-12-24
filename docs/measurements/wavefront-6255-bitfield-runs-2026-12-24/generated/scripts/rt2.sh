#!/bin/bash
# Eight placements of each build, base head head base at each; cycles, instructions, mispredicts and loads that waited for a store.
cd "$(dirname "$0")"; : > rt2.csv
E=cycles:u,instructions:u,branch-misses:u,ls_bad_status2.stli_other:u
for r in 1 2; do for p in $(seq 0 15); do for v in base head head base; do
  taskset -c 2 perf stat -x, -e $E -o p2.txt ./s-$v-$p :memory: < w.sql > o.txt || exit 1
  echo "$r,$p,$v,$(cut -d, -f1 p2.txt | grep -E '^[0-9<]' | tr '\n' ',')" >> rt2.csv
done; done; done
md5sum o.txt
