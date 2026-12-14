#!/bin/bash
# buster#3820 G1: where Lua's calls and arithmetic scripts spend their cycles in each path's build (perf record, one
# lock hold, untimed apart from the profile itself), and musl's workload.
set -uo pipefail
W=$HOME/buster-fast-bench/3820-claude-g1
T=/tmp/3820-claude-g1
O=$HOME/buster-fast-bench/compare-claude-hlhm2c
P=$W/results/profile
mkdir -p $P
cd $O/scripts
for s in calls arithmetic; do
  for c in direct tape; do
    taskset -c 2 perf record -q -e cycles:u -c 200000 -o $P/$s.$c.data $T/bin/lua-$c lua/$s.lua > /dev/null 2>&1
    perf report -i $P/$s.$c.data --stdio --sort sym,dso 2>/dev/null | grep -v "^#" | grep -v "^$" | head -25 > $P/$s.$c.top
  done
done
for c in direct tape; do
  taskset -c 2 perf record -q -e cycles:u -c 200000 -o $P/musl.$c.data $T/musl-rt/bench-$c 1 > /dev/null 2>&1
  perf report -i $P/musl.$c.data --stdio --sort sym,dso 2>/dev/null | grep -v "^#" | grep -v "^$" | head -25 > $P/musl.$c.top
done
echo profile-done
