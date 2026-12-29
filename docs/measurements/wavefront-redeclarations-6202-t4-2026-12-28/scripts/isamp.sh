#!/bin/bash
# isamp.sh ARM...: samples of user instructions by symbol for each arm (c/ARM), over musl, sqlite3 and Lua
cd "$(dirname "$0")"; I=$HOME/buster-fast-bench/claude-6202-t4-head-sweep-a1f5f8166d055299/wavefront-inputs; W=/dev/shm/claude-6202-smp; rm -rf $W; mkdir -p $W/o; rm -f isamp.done isamp.*.txt
M=$I/corpus/libc/musl; G=$I/corpus/musl-generated/obj; H=$PWD
for a in "$@"; do cp c/$a $W/$a; done; cp jit $W/jit
cd $W/o; F=$(sed "s#^#$M/#" $H/c/m1336.lst)
for a in "$@"; do
 r(){ n=$1; u=$2; shift 2; taskset -c 3 perf record -q -e instructions:u -c 200003 -o $W/$a.$u.data -- sh -c 'n=$1; shift; while [ $n -gt 0 ]; do ../jit "$@"; n=$((n-1)); done' x $n "$@" > /dev/null 2>&1; perf report -i $W/$a.$u.data --stdio -n --sort symbol 2>/dev/null | grep -v '^#' | grep . > $H/isamp.$a.$u.txt; }
 r 250 musl $W/$a -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$G/src/internal -I$M/src/include -I$M/src/internal -I$G/include -I$M/include -c $F
 r 300 sqlite3 $W/$a -w -c $I/corpus/sqlite/sqlite3.c -o x.o
 r 300 lua $W/$a -w -DLUA_USE_LINUX -c $I/lua/src/*.c
done
rm -rf $W; echo ok > $H/isamp.done
