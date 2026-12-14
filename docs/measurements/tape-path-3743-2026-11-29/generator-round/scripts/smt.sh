#!/bin/bash
# smt.sh NAME: what the second hardware thread of one core is worth for the tape path: 20 whole compiles of sqlite3.c
# alone on one thread; then two such loops at once on the two threads of one core; then on two cores. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
export FEATURES=$W/features.txt
bin=bin/tape-$1-p0; [ -x $bin ] || bin=bin/tape-h0; echo "binary: $bin"
a=4; b=$(tr ',-' '  ' < /sys/devices/system/cpu/cpu$a/topology/thread_siblings_list | awk -v a=$a '{ for (i = 1; i <= NF; i++) if ($i != a) print $i }' | head -1); c=6
echo "threads: $a and its sibling $b; another core's $c ($(cat /sys/devices/system/cpu/cpu$a/topology/thread_siblings_list))"
one() { taskset -c $1 perf stat -r 40 -e cycles:u,instructions:u,branch-misses:u,cycles:k $bin "${H[@]}" -o /dev/shm/3743-smt-$1.o 2>&1 | grep -E "cycles:u|instructions:u|branch-misses|cycles:k|elapsed" | cut -c1-70; rm -f /dev/shm/3743-smt-$1.o; }
for round in 1 2; do
  echo "== alone on $a, round $round"; one $a
  echo "== at once on $a and $b (one core), round $round"
  one $a > /tmp/3743-smt-a.txt & one $b > /tmp/3743-smt-b.txt & wait
  sed "s/^/  [$a] /" /tmp/3743-smt-a.txt; sed "s/^/  [$b] /" /tmp/3743-smt-b.txt
  echo "== at once on $a and $c (two cores), round $round"
  one $a > /tmp/3743-smt-a.txt & one $c > /tmp/3743-smt-b.txt & wait
  sed "s/^/  [$a] /" /tmp/3743-smt-a.txt; sed "s/^/  [$c] /" /tmp/3743-smt-b.txt
done
