#!/bin/bash
# prof-calls.sh DIR ROUNDS "SEEDS" ARM...: cycles:u of Lua's calls by function, in M a run, for each arm and seed
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); d=$1; n=$2; seeds=$3; shift 3; W=/dev/shm/6460p; rm -rf $W; mkdir -p $W; cd $D/lua
for s in $seeds; do for a in "$@"; do cp $D/$d/$a.lua.$s $W/lua
perf record -q -e cycles:u -c 200003 -o $W/p -- taskset -c 2 bash -c "for ((i = 0; i < $n; i += 1)); do $W/lua calls.lua > /dev/null; done" 2>/dev/null
perf report -q -i $W/p --comm lua --sort symbol --stdio -F sample,sym 2>/dev/null | awk -v a=$a -v s=$s -v n=$n '$1+0>0{printf "%s %s %s %.2f\n", a, s, $3, $1*200003/n/1e6}'; done; done; rm -rf $W
