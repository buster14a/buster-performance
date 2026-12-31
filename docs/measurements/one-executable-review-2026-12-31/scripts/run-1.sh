#!/bin/bash
cd "$(dirname "$0")"; W=$(mktemp -d /dev/shm/rvw.XXXX); trap 'rm -rf $W' EXIT
cp sqlite3.c shell.c sqlite3.h $W/ 2>/dev/null
for c in 0 1 2 3; do for v in buster-cc cc-v1 cc-v2 cc-v3 buster-opt; do cp $v $W/$v.$c; done; done
E=instructions:u,cycles:u,cycles:k,branch-misses:u,branches:u
cd $W
for r in $(seq 0 23); do for f in sqlite3 shell; do for v in buster-cc cc-v1 cc-v2 cc-v3 buster-cc opt0; do
 b=$v; x=; [ $v = opt0 ] && { b=buster-opt; x=-O0; }
 taskset -c 2 perf stat -x, -o o.txt -e $E ./$b.$((r%4)) $x -w -c $f.c -o out.o 2>/dev/null
 awk -F, -v f=$f -v v=$v -v r=$r '/^[0-9]/{printf "%s,%s,%s,%s,%s\n",f,v,r,$3,$1}' o.txt
done; done; done
