#!/bin/bash
# mispredicted branches by function and address at p3168 and p2112, base and head interleaved; then every set of samples by function
D=$1; O=$2; P=${PERF:-perf}; H=$(dirname $0); rm -rf $O; mkdir -p $O/base $O/head; cd $O || exit 1
mapfile -t lua < <(ls $D/wavefront-inputs/lua/src/*.c | grep -v /luac.c)
[ ${#lua[@]} -gt 20 ] || { echo "no lua"; exit 1; }
for r in ${ROUNDS:-1 2 3 4 5 6 7 8}; do for p in p3168 p2112; do for a in base head head base; do
  cd $O/$a; b=$O/cc.$a.$p.$r.$RANDOM$RANDOM; cp $D/$a/$p/buster-cc $b
  taskset -c 2 $P record -q -N -B -e branch-misses:u -c 2003 -o $O/$a.$p.$r.$RANDOM$RANDOM.data -- bash -c 'b=$1; shift; for i in $(seq 12); do "$b" "$@"; done' x $b -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}" >/dev/null 2>>$O/err
  rm -f $b
done; done; done
ls $O/*.data | wc -l
