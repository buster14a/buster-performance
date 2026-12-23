#!/bin/bash
cd ~/buster-fast-bench/5968-claude; I=$PWD/wavefront-inputs; o=$PWD/out
for r in 1 2 3; do for a in base head; do
taskset -c 2 perf stat -r 15 -x, -e instructions:u,cycles:u,branch-misses:u $o/$a/p0/buster-wf-cc -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$I/corpus/sqlite $I/corpus/sqlite/sqlite3.c -o /dev/shm/p5968.o 2>&1 | awk -F, -v a=$a '{printf "sqlite %s %s %s; ",a,$3,$1} END{print ""}'
(cd /dev/shm && mkdir -p p5968 && cd p5968 && taskset -c 2 perf stat -r 15 -x, -e instructions:u,cycles:u,branch-misses:u $o/$a/p0/buster-wf-cc -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls $I/lua/src/*.c | grep -v luac.c) 2>&1 | awk -F, -v a=$a '{printf "lua %s %s %s; ",a,$3,$1} END{print ""}')
(cd /dev/shm/p5968 && taskset -c 2 perf stat -r 15 -x, -e instructions:u,cycles:u,branch-misses:u $o/$a/p0/buster-wf-cc -w -c $I/c-testsuite/tests/single-exec/*.c 2>&1 | awk -F, -v a=$a '{printf "ctest %s %s %s; ",a,$3,$1} END{print ""}')
done; done; rm -rf /dev/shm/p5968 /dev/shm/p5968.o
