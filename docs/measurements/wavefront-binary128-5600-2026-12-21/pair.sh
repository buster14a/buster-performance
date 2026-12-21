#!/bin/sh
# usage: pair.sh UNIT (sqlite3 or shell): paired base/head fresh-process timing of buster-wf-cc on the 9700X.
set -eu
cd ~/buster-fast-bench/5600-claude
u=$1
bytes=$(stat -c %s sq/$u.c)
./buster-wf-cc-base --version > /dev/null 2>&1 || true
./wf_bench --cpu 2 --reps 31 --bytes "$bytes" --raw "pair-$u.raw" --pair -- \
    base ./buster-wf-cc-base -c -w -Isq sq/$u.c -o /dev/shm/5600-base-$u.o ::: \
    head ./buster-wf-cc-head -c -w -Isq sq/$u.c -o /dev/shm/5600-head-$u.o
cmp /dev/shm/5600-base-$u.o /dev/shm/5600-head-$u.o > /dev/null 2>&1 && echo "$u objects identical" || echo "$u objects differ"
perf stat -x, -r 5 -e cycles,instructions,branch-misses -- taskset -c 2 ./buster-wf-cc-base -c -w -Isq sq/$u.c -o /dev/shm/5600-base-$u.o 2>&1 | sed 's/^/base /'
perf stat -x, -r 5 -e cycles,instructions,branch-misses -- taskset -c 2 ./buster-wf-cc-head -c -w -Isq sq/$u.c -o /dev/shm/5600-head-$u.o 2>&1 | sed 's/^/head /'
rm -f /dev/shm/5600-base-$u.o /dev/shm/5600-head-$u.o
