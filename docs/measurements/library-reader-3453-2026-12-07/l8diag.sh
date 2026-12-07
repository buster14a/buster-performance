#!/bin/bash
# One hold: where a read of a large library spends its cycles. l8diag.sh NAME OUT
name=$1
out=$2
{
for lib in "/usr/lib/libgcc_s.so.1 50000" "/usr/lib/libc.so.6 5000" "/usr/lib/libstdc++.so.6 1000"
do
    set -- $lib
    for phase in 5 6 7
    do
        echo "== $name phase $phase $1"
        timeout 20 taskset -c 2 ./compiler-$name benchmark-import --phases $phase --reads $2 --library $1 2>&1 | tail -1
    done
done
A=cycles,instructions,ls_dmnd_fills_from_sys.local_l2,ls_dmnd_fills_from_sys.local_ccx,ls_bad_status2.stli_other,ls_stlf
B=ls_misal_loads.ma64,ls_misal_loads.ma4k,ls_l1_d_tlb_miss.all,de_no_dispatch_per_slot.backend_stalls,de_no_dispatch_per_slot.no_ops_from_frontend,ls_hw_pf_dc_fills.local_l2
C=de_dispatch_stall_cycle_dynamic_tokens_part1.load_queue_rsrc_stall,de_dispatch_stall_cycle_dynamic_tokens_part1.store_queue_rsrc_stall,de_dispatch_stall_cycle_dynamic_tokens_part2.retq,de_dispatch_stall_cycle_dynamic_tokens_part1.fp_sch_rsrc_stall,de_dispatch_stall_cycle_dynamic_tokens_part1.int_phy_reg_file_rsrc_stall,ls_dispatch.ld_st_dispatch
for compiler in $name l0
do
    for events in $A $B $C
    do
        echo "== perf stat compiler-$compiler libc 5000 reads"
        timeout 20 perf stat -x, -e $events taskset -c 2 ./compiler-$compiler benchmark-import --reads 5000 --library /usr/lib/libc.so.6 2>&1 | cut -d, -f1,3 | tail -7
    done
done
} > $out 2>&1
