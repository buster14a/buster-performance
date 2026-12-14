#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
for r in 1 2 3; do
for v in b0 r2 r3 r4; do
  for size in 32 64; do
    perf stat -x, -e instructions:u,cycles:u,branch-misses:u,branches:u -o c1.tmp taskset -c 2 ./compiler-$v benchmark-ir --only verify --passes 7 --instructions $size --rows abi --every 16 > /dev/null 2>&1
    echo "$v $size $r $(cut -d, -f1 c1.tmp | grep -v '^#' | tr '\n' ' ')"
  done
done
done
