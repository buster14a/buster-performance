#!/bin/bash
# cycle samples of buster-cc over lua33, eight placements an arm, interleaved
D=$HOME/buster-fast-bench/claude-5573-sweep-788cc3b9bb48d449; O=/dev/shm/claude-5573-prof; rm -rf $O; mkdir -p $O; cd $O
mapfile -t lua < <(ls $D/wavefront-inputs/lua/src/*.c | grep -v /luac.c)
for r in 1 2 3; do for p in p0 p528 p1056 p1584 p2112 p2640 p3168 p3696; do for a in base head; do
  mkdir -p $O/$a; cd $O/$a
  taskset -c 2 perf record -q -N -B -e cycles:u -c 100003 -o $O/$a.$p.$r.data -- bash -c 'b=$1; shift; for i in $(seq 25); do "$b" "$@"; done' x $D/$a/$p/buster-cc -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}" >/dev/null 2>$O/err.$a.$p.$r
done; done; done
ls $O/*.data | wc -l
