#!/bin/bash
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-2924 EXCLUSIVE_TITLE='link-foreign twins' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2924
mkdir -p p10
P1=de_dispatch_stall_cycle_dynamic_tokens_part1
P2=de_dispatch_stall_cycle_dynamic_tokens_part2
G1=cycles:u,$P1.fp_sch_rsrc_stall:u,$P1.int_phy_reg_file_rsrc_stall:u,$P1.load_queue_rsrc_stall:u,$P1.store_queue_rsrc_stall:u,$P1.taken_brnch_buffer_rsrc:u
G2=cycles:u,$P2.ag_tokens:u,$P2.al_tokens:u,$P2.ex_flush_recovery:u,$P2.retq:u,ex_no_retire.not_complete:u
G3=cycles:u,ex_no_retire.empty:u,ex_no_retire.all:u,de_no_dispatch_per_slot.backend_stalls:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,ls_bad_status2.stli_other:u
G4=cycles:u,bp_l1_tlb_miss_l2_tlb_miss.if4k:u,ls_l1_d_tlb_miss.all:u,ex_ret_ops:u,ls_misal_loads.ma64:u,ls_misal_loads.ma4k:u
for c in "$@"; do
    for flag in "" --scalar; do
        cat > p10/loop.sh <<LOOP
#!/bin/bash
for i in \$(seq 1 200); do ./compiler-$c link-foreign $flag --lanes 1 -static -o /tmp/claude-fable-gc-out \$(cat lg-h1/objects.txt); done
LOOP
        chmod +x p10/loop.sh
        n=1
        for g in $G1 $G2 $G3 $G4; do
            ~/buster-fast-bench/exclusive.sh perf stat -x, -e $g -o p10/$c$flag-$n.stat taskset -c 2 ./p10/loop.sh > /dev/null 2>&1
            n=$((n + 1))
        done
    done
done
echo done > p10/done
