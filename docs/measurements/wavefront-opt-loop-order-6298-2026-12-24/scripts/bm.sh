#!/bin/bash
cd ~/buster-fast-bench/6298-claude/lua; W=/dev/shm/6298-bm; mkdir -p $W
for a in main fix; do for p in 0 16; do cp ../out/$a.lua.$p $W/$a.$p; perf record -q -e branch-misses:u -c 500 -o $W/$a.$p.data taskset -c 2 $W/$a.$p calls.lua > /dev/null 2>&1; echo "== $a $p"; perf script -i $W/$a.$p.data -F ip,sym,symoff 2>/dev/null | awk '{print $2}' | sort | uniq -c | sort -rn | head -14; done; done; rm -rf $W
