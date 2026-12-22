#!/bin/bash
# one hold: the whole sweep over sqlite3.c and Lua, base and head interleaved
cd "$(dirname "$0")"; set -u; mkdir -p /dev/shm/g6052 out
cat owner-wait >/dev/null 2>&1
LUA=$(ls lua/*.c | grep -v luac.c)
for p in 0 528 1056 1584 2112 2640 3168 3696; do
  timeout 60 ./wf_bench --reps 21 --copies 2 --copy-dir /dev/shm/g6052 --raw out/sq$p.raw --pair -- base ./base-cc-p$p -c -w -Isq sq/sqlite3.c -o /dev/shm/g6052/a.o ::: head ./head-cc-p$p -c -w -Isq sq/sqlite3.c -o /dev/shm/g6052/b.o > out/sq$p.txt 2>&1 || echo "sq $p failed"
  timeout 60 ./wf_bench --reps 21 --copies 2 --copy-dir /dev/shm/g6052 --raw out/sh$p.raw --pair -- base ./base-cc-p$p -c -w -Isq sq/shell.c -o /dev/shm/g6052/a.o ::: head ./head-cc-p$p -c -w -Isq sq/shell.c -o /dev/shm/g6052/b.o > out/sh$p.txt 2>&1 || echo "sh $p failed"
done
for f in sq/sqlite3.c sq/shell.c lua/lvm.c lua/lparser.c; do for a in base head; do
  taskset -c 2 perf stat -r 5 -x, -e instructions:u,branch-misses:u ./$a-cc-p0 -c -w -Isq -Ilua $f -o /dev/shm/g6052/a.o 2>&1 | cut -d, -f1,3 | sed "s|^|$f $a |"; done; done > out/ins.txt
rm -rf /dev/shm/g6052; echo finished
