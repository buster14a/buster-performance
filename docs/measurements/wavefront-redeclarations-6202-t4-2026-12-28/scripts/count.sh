#!/bin/bash
# count.sh ARM...: user instructions, cycles and misses of each arm on the corpora of the sweep's inputs
cd "$(dirname "$0")"; I=$HOME/buster-fast-bench/claude-6202-t4-head-sweep-a1f5f8166d055299/wavefront-inputs; W=/dev/shm/claude-6202-cnt; rm -rf $W; mkdir -p $W/o; rm -f count.out
for a in "$@"; do cp c/$a $W/$a; done
E=instructions:u,cycles:u,branch-misses:u,L1-icache-load-misses:u,L1-dcache-load-misses:u
s(){ u=$1; r=$2; shift 2; for a in "${A[@]}"; do (cd $W/o; taskset -c 3 perf stat -x, -r $r -e $E $W/$a -w "$@" 2>&1 >/dev/null | awk -F, -v a=$a -v u=$u '{printf "%s %s %s %s\n",u,a,$3,$1}') >> count.out; done; }
A=("$@"); M=$I/corpus/libc/musl; G=$I/corpus/musl-generated/obj
s sqlite3 5 -c $I/corpus/sqlite/sqlite3.c -o x.o
s shell 5 -c $I/corpus/sqlite/shell.c -o x.o
s lua 5 -DLUA_USE_LINUX -c $I/lua/src/*.c
s musl 20 -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$G/src/internal -I$M/src/include -I$M/src/internal -I$G/include -I$M/include -c $(sed "s#^#$M/#" c/m1336.lst)
rm -rf $W; echo ok > count.done
