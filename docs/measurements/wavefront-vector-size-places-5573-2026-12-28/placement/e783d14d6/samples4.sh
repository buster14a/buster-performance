#!/bin/bash
# cycle samples of buster-cc over lua33, base and head interleaved, p3168 four times as often as the other placements
D=$1; O=$2; P=${PERF:-perf}; rm -rf $O; mkdir -p $O/base $O/head; cd $O || exit 1
mapfile -t lua < <(ls $D/wavefront-inputs/lua/src/*.c | grep -v /luac.c)
[ ${#lua[@]} -gt 20 ] || { echo "no lua: ${#lua[@]}"; exit 1; }
for r in ${ROUNDS:-1 2 3 4}; do for p in p3168 p0 p528 p3168 p1056 p1584 p3168 p2112 p2640 p3168 p3696; do for a in base head head base; do
  cd $O/$a; b=$O/cc.$a.$p.$r.$RANDOM$RANDOM; cp $D/$a/$p/buster-cc $b
  taskset -c 2 $P record -q -N -B -e cycles:u -c 100003 -o $O/$a.$p.$r.$RANDOM$RANDOM.data -- bash -c 'b=$1; shift; for i in $(seq 12); do "$b" "$@"; done' x $b -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}" >/dev/null 2>>$O/err
  rm -f $b
done; done; done
ls $O/*.data 2>/dev/null | wc -l; sort $O/err | uniq -c | head -5
# counters of whole passes over lua33, fresh copies, base and head interleaved
for r in ${ROUNDS:-1 2 3 4 5 6}; do for p in p3168 p2112; do for a in base head head base; do for g in cycles:u,instructions:u,branch-misses:u,l2_cache_req_stat.ic_fill_miss:u cycles:u,ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u,ls_any_fills_from_sys.all:u cycles:u,ls_bad_status2.stli_other:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u; do
  b=$O/cc.$RANDOM$RANDOM; cp $D/$a/$p/buster-cc $b; cd $O/$a
  taskset -c 2 $P stat -x, -e $g -o $O/stat.$a.$p.$r.$RANDOM$RANDOM -- bash -c 'b=$1; shift; for i in $(seq 8); do "$b" "$@"; done' x $b -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}" >/dev/null 2>>$O/err
  rm -f $b
done; done; done; done
ls $O/stat.* 2>/dev/null | wc -l
