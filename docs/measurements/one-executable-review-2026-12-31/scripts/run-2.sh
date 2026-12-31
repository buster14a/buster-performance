#!/bin/bash
cd "$(dirname "$0")"; P=../pk; W=$(mktemp -d /dev/shm/rvw.XXXX); trap 'rm -rf $W' EXIT
cp $P/sqlite3.c $P/shell.c $P/sqlite3.h $W/
for c in 0 1 2 3; do for v in buster-cc cc-v1 cc-v2 cc-v3 buster-opt; do cp $P/$v $W/$v.$c; done; cp opt-ccflags $W/opt-ccflags.$c; done
E=instructions:u,cycles:u,cycles:k,branch-misses:u,branches:u
cd $W; A=(buster-cc cc-v1 cc-v2 cc-v3 opt0 optcc0)
for f in sqlite3 shell; do for r in $(seq 0 23); do for i in 0 1 2 3 4 5; do v=${A[$(((i+r)%6))]}
 b=$v; x=; [ $v = opt0 ] && { b=buster-opt; x=-O0; }; [ $v = optcc0 ] && { b=opt-ccflags; x=-O0; }
 for t in 1 2; do taskset -c 2 perf stat -x, -o o.txt -e $E ./$b.$((r%4)) $x -w -c $f.c -o out.o 2>/dev/null; done
 awk -F, -v f=$f -v v=$v -v r=$r '/^[0-9]/{printf "%s,%s,%s,%s,%s\n",f,v,r,$3,$1}' o.txt
done; done; done
