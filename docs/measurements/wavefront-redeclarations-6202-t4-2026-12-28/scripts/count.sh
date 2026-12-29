#!/bin/bash
# count.sh ARM...: user instructions and branch misses of each arm on the corpora of the sweep's inputs
cd "$(dirname "$0")"; I=$HOME/buster-fast-bench/claude-6202-t4-head-sweep-a1f5f8166d055299/wavefront-inputs; W=/dev/shm/claude-6202-cnt; rm -rf $W; mkdir -p $W/o; rm -f count.out
for a in "$@"; do cp c/$a $W/$a; done
s(){ u=$1; shift; for a in "${A[@]}"; do (cd $W/o; taskset -c 3 perf stat -x, -r 5 -e instructions:u,branch-misses:u,cycles:u $W/$a -w "$@" 2>&1 >/dev/null | awk -F, -v a=$a -v u=$u '{printf "%s %s %s %s\n",u,a,$3,$1}') >> count.out; done; }
A=("$@")
s sqlite3 -c $I/corpus/sqlite/sqlite3.c -o x.o
s shell -c $I/corpus/sqlite/shell.c -o x.o
s lua -DLUA_USE_LINUX -c $I/lua/src/*.c
rm -rf $W; echo ok > count.done
