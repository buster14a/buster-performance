#!/bin/bash
# fe.sh NAME: the fused harness's front-end counters on sqlite3.c (31 compiles in a process, user mode): where its ops
# come from, the instruction cache's and the op cache's misses, the kinds of mispredicted branches.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
name=$1
for events in "cycles:u,instructions:u,ex_ret_ops:u,de_src_op_disp.op_cache:u,de_src_op_disp.x86_decoder:u" \
              "cycles:u,ic_tag_hit_miss.instruction_cache_miss:u,ic_cache_fill_l2:u,ic_cache_fill_sys:u,bp_l1_tlb_miss_l2_tlb_hit:u,bp_l1_tlb_miss_l2_tlb_miss.all:u" \
              "cycles:u,op_cache_hit_miss.op_cache_miss:u,op_cache_hit_miss.all_op_cache_accesses:u,de_op_queue_empty:u,bp_de_redirect:u" \
              "cycles:u,ex_ret_brn_misp:u,ex_ret_brn_ind_misp:u,ex_ret_near_ret_mispred:u,ex_ret_brn_tkn_misp:u,ex_ret_ind_brch_instr:u" \
              "cycles:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u,bp_redirects.resync:u,bp_redirects.ex_redir:u"; do
  perf stat -x, -e "$events" ./run.sh $name --repeat 31 -o /dev/shm/3743-int-fe.o 2>&1 >/dev/null | awk -F, '{ printf "%14.0f a compile  %s\n", $1 / 31, $3 }'
done
rm -f /dev/shm/3743-int-fe.o
