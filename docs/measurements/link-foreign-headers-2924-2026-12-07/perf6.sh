#!/bin/bash
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-2924 EXCLUSIVE_TITLE='link-foreign twins' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2924
mkdir -p p6
G1=cycles:u,instructions:u,ls_dmnd_fills_from_sys.local_l2:u,ls_dmnd_fills_from_sys.local_ccx:u,ls_dmnd_fills_from_sys.dram_io_all:u,ls_hw_pf_dc_fills.all:u
G2=cycles:u,ls_l1_d_tlb_miss.all:u,ex_ret_brn_misp:u,ex_no_retire.load_not_complete:u,ex_no_retire.not_complete:u,de_no_dispatch_per_slot.backend_stalls:u
G3=cycles:u,ex_no_retire.empty:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,ls_bad_status2.stli_other:u,ex_ret_ucode_ops:u,ls_int_taken:u
for run in main:exact main:vector a:vector; do
    c=${run%%:*}; v=${run##*:}; n=1
    for g in $G1 $G2 $G3; do
        ~/buster-fast-bench/exclusive.sh perf stat -x, -e $g -o p6/$c-$v-$n.stat taskset -c 2 ./compiler-$c benchmark-foreign-gc --counts 4096 --only all --runs 41 --order no-gc-$v > p6/$c-$v-$n.txt 2>&1
        n=$((n + 1))
    done
done
echo done > p6/done
