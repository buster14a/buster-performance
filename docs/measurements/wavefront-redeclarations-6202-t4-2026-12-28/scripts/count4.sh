#!/bin/bash
# count4.sh "ARM..." CORPUS...: arms at eight places by turns, three fresh copies each. base and head are the sweep's, others are in pads/ARM/cc-pN
cd "$(dirname "$0")"; S=$HOME/buster-fast-bench/claude-6202-statements-sweep-bff5df7983de15a9; I=$S/wavefront-inputs; W=/dev/shm/claude-6202-cnt; rm -rf $W; mkdir -p $W/o; rm -f count4.out count4.done
A=($1); shift; E=instructions:u,cycles:u,branch-misses:u,L1-icache-load-misses:u,L1-dcache-load-misses:u
for c in 0 1 2; do for p in 0 528 1056 1584 2112 2640 3168 3696; do for a in "${A[@]}" $(printf '%s\n' "${A[@]}" | tac); do
case $a in base|head) f=$S/$a/p$p/buster-cc;; *) f=pads/$a/cc-p$p;; esac; cp $f $W/d
for u in "$@"; do case $u in lua) X=(-DLUA_USE_LINUX -c $I/lua/src/*.c);; shell) X=(-c $I/corpus/sqlite/shell.c -o x.o);; esac
(cd $W/o; taskset -c 3 perf stat -x, -r 3 -e $E $W/d -w "${X[@]}" 2>&1 >/dev/null | awk -F, -v a=$a -v u=$u -v p=$p -v c=$c '{printf "%s %s %s %s %s %s\n",u,p,a,c,$3,$1}') >> count4.out; done; done; done; done
rm -rf $W; echo ok > count4.done
