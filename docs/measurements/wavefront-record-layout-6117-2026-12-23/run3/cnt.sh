#!/bin/bash
# Counters of base and head on Lua at three placements, interleaved.
cd ~/buster-fast-bench/6189-claude; D=$PWD; I=$D/inputs/corpus; O=/dev/shm/6189-cnt; mkdir -p $O; cd $O
H="-nostdinc -isystem $I/headers/usr/lib/clang/23/include -isystem $I/headers/usr/include"
a="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -w $H -c $(ls $D/inputs/lua/src/*.c | grep -v /luac.c | tr '\n' ' ')"
for n in 0 1056 2112; do for k in 1 2 3; do for ev in instructions:u,cycles:u,cycles:k,ex_ret_brn_misp:u,ic_tag_hit_miss.instruction_cache_miss:u op_cache_hit_miss.op_cache_miss:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u,cycles:u,l2_cache_req_stat.ic_fill_miss:u; do for b in base head; do
echo "== $n $b"; taskset -c 2 perf stat -r 20 -x, -e $ev $D/bin/cc-$b$n $a 2>&1 | cut -d, -f1,3; done; done; done; done
