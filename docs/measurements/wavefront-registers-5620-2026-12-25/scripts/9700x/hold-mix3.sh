#!/bin/bash
# this session's own hold: two sets of variants, then counters of the slow and the healed luaD_precall
D=$(cd "$(dirname "$0")" && pwd)
"$D/hold-set.sh" 7 mix3.txt calls:T,asm,e1,e2,e3,e4,e5,e6,e8,e12,v0,v2,v4,v8,at2,at3,at4,at5,same,ld4 tables:T,S3,S34,S34h,o_lapi,f_push,f_comp,f_callk,f_geti,f_nopush,f_scomp,f_aux
export LC_ALL=C; W=/dev/shm/5620p; rm -rf $W; mkdir -p $W; for a in asm e4 S3 e8; do cp $D/mix/$a.0 $W/$a; done; cd $D/lua
G=(cycles:u,instructions:u,ex_no_retire.load_not_complete:u,ex_no_retire.not_complete:u,ex_no_retire.empty:u,ex_no_retire.other:u
   cycles:u,ls_stlf:u,ls_bad_status2.stli_other:u,ls_dispatch.ld_dispatch:u,ls_dispatch.store_dispatch:u,ls_dispatch.ld_st_dispatch:u
   cycles:u,ex_div_busy:u,ex_div_count:u,ex_ret_brn_misp:u,bp_redirects.all:u,ex_ret_ops:u
   cycles:u,de_dispatch_stall_cycle_dynamic_tokens_part2.al_tokens:u,de_dispatch_stall_cycle_dynamic_tokens_part2.ag_tokens:u,de_dispatch_stall_cycle_dynamic_tokens_part2.ex_flush_recovery:u,de_dispatch_stall_cycle_dynamic_tokens_part2.retq:u,de_op_queue_empty:u
   cycles:u,de_src_op_disp.all:u,de_src_op_disp.op_cache:u,de_no_dispatch_per_slot.backend_stalls:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,ls_dmnd_fills_from_sys.all:u)
for r in 1 2 3 4 5; do for a in asm e4 S3 e8; do for g in "${G[@]}"; do
    perf stat -x, -e $g -o $W/s taskset -c 2 $W/$a calls.lua > /dev/null 2>&1; awk -F, -v p="calls $a $r" '/^[0-9]/ {print p, $3, $1}' $W/s >> $D/out/pmc3.txt
done; done; done; rm -rf $W
