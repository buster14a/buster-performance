#!/bin/bash
# why.sh: counters and cycle samples of Lua's calls and tables, today's code against step 4's, in one hold
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); W=/dev/shm/5620w; rm -rf $W; mkdir -p $W $D/why; o=$D/why/counters.txt; : > $o
for a in T S3 S34 S234; do cp $D/prog/$a.lua.0 $W/$a; done; cd $D/lua
G=(cycles:u,instructions:u,branch-misses:u,ls_stlf:u,ls_bad_status2.stli_other:u,bp_redirects.resync:u
   cycles:u,de_no_dispatch_per_slot.backend_stalls:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,op_cache_hit_miss.op_cache_miss:u,op_cache_hit_miss.op_cache_hit:u
   cycles:u,ls_dispatch.ld_dispatch:u,ls_dispatch.store_dispatch:u,ls_dispatch.ld_st_dispatch:u,ls_misal_loads.ma64:u,ls_misal_loads.ma4k:u
   cycles:u,de_dispatch_stall_cycle_dynamic_tokens_part1.store_queue_rsrc_stall:u,de_dispatch_stall_cycle_dynamic_tokens_part1.load_queue_rsrc_stall:u,de_dispatch_stall_cycle_dynamic_tokens_part1.int_phy_reg_file_rsrc_stall:u,de_dispatch_stall_cycle_dynamic_tokens_part2.retq:u,de_dispatch_stall_cycle_dynamic_tokens_part2.al_tokens:u)
for s in calls tables closures; do for a in T S3 S34 S234; do for g in "${G[@]}"; do for r in 1 2 3; do
    perf stat -x, -e $g -o $W/s taskset -c 2 $W/$a $s.lua > /dev/null 2>&1; awk -F, -v p="$s $a $r" '/^[0-9]/ {print p, $3, $1}' $W/s >> $o
done; done; done; done
for s in calls tables; do for a in T S34; do perf record -q -e cycles:u -c 20011 -o $D/why/$s.$a.data taskset -c 2 $W/$a $s.lua > /dev/null 2>&1; done; done
cp $W/T $D/why/T; cp $W/S34 $D/why/S34; rm -rf $W
