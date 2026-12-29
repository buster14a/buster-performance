#!/bin/bash
# cycle samples of buster-cc over lua33, eight placements an arm, interleaved; then samples by function
D=$1; O=$2; P=${PERF:-perf}; rm -rf $O; mkdir -p $O; cd $O || exit 1
mapfile -t lua < <(ls $D/wavefront-inputs/lua/src/*.c | grep -v /luac.c)
for r in 1 2 3 4 5; do for p in p0 p528 p1056 p1584 p2112 p2640 p3168 p3696; do for a in base head fix fix head base; do
  mkdir -p $O/$a; cd $O/$a; cp $D/$a/$p/buster-cc $O/cc.$a.$p.$r.$RANDOM; b=$(ls -t $O/cc.$a.$p.$r.* | head -1)
  taskset -c 2 $P record -q -N -B -e cycles:u -c 100003 -o $O/$a.$p.$r.$RANDOM.data -- bash -c 'b=$1; shift; for i in $(seq 12); do "$b" "$@"; done' x $b -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}" >/dev/null 2>>$O/err
  rm -f $b
done; done; done
ls $O/*.data 2>/dev/null | wc -l; sort $O/err | uniq -c | head -5
