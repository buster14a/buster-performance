#!/bin/bash
# fx.sh: page faults and cycles of one empty-unit and one Lua lzio compile by main3, pr3 and pr4's first placements,
# 6 rounds of 40 compiles each, the order rotating; on CPU 2.
S=$HOME/buster-fast-bench/3743-claude-homes-cost/shifts
E=$HOME/buster-fast-bench/3820-claude-g1/empty.c
L=/tmp/3743-claude-homes-cost-rt/O/inputs/lua-5.4.8/src/lzio.c
cd /dev/shm && mkdir -p fx4327 && cd fx4327
set -- main3 pr3 pr4
for r in 0 1 2 3 4 5; do
  for i in 0 1 2; do
    k=$(( (i + r) % 3 + 1 )); c=${!k}
    for u in empty lzio; do
      src=$E; [ $u = lzio ] && src="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $L"
      perf stat -x, -r 40 -e page-faults,cycles:u,cycles:k -- taskset -c 2 $S/$c/compiler-0 -c $src -o x.o 2>&1 >/dev/null | awk -F, -v c=$c -v u=$u -v r=$r '{printf "%s %s %s %s %s\n", r, u, c, $3, $1}'
    done
  done
done
cd /dev/shm && rm -rf fx4327
