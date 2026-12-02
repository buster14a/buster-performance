#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ../settings.sh
bundle=$1 round=$2 workload=$3
shift 3
variants=("$@")
case $bundle in
    source|idiv|precalls|idiv-operations|idiv-dependence) events='cycles:u,instructions:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_src_op_disp.op_cache:u,de_src_op_disp.x86_decoder:u' ;;
    opcache) events='cycles:u,op_cache_hit_miss.op_cache_hit:u,op_cache_hit_miss.op_cache_miss:u,cpu/event=0x1a0,umask=1,cmask=8,name=empty_dispatch_cycles/u,de_no_dispatch_per_slot.no_ops_from_frontend:u' ;;
    cache) events='cycles:u,branches:u,branch-misses:u,ic_cache_fill_l2:u,ic_tag_hit_miss.instruction_cache_miss:u' ;;
    delivery) events='cycles:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u,de_dispatch_stall_cycle_dynamic_tokens_part1.taken_brnch_buffer_rsrc:u,de_op_queue_empty:u' ;;
    prediction) events='cycles:u,bp_l2_btb_correct:u,bp_de_redirect:u,bp_redirects.all:u,branch-misses:u' ;;
    tokens1) events='cycles:u,de_dispatch_stall_cycle_dynamic_tokens_part1.int_phy_reg_file_rsrc_stall:u,de_dispatch_stall_cycle_dynamic_tokens_part1.load_queue_rsrc_stall:u,de_dispatch_stall_cycle_dynamic_tokens_part1.store_queue_rsrc_stall:u,de_no_dispatch_per_slot.backend_stalls:u' ;;
    tokens2) events='cycles:u,de_dispatch_stall_cycle_dynamic_tokens_part2.al_tokens:u,de_dispatch_stall_cycle_dynamic_tokens_part2.ag_tokens:u,de_dispatch_stall_cycle_dynamic_tokens_part2.ex_flush_recovery:u,de_dispatch_stall_cycle_dynamic_tokens_part2.retq:u' ;;
    cycles|current) events='cycles:u,instructions:u' ;;
    *) exit 2 ;;
esac
mkdir -p "runs/$bundle/$workload/r$round"
run_dir=$PWD/runs/$bundle/$workload/r$round
# The rotation alternates which member of a pair runs first. Round 0 is the
# same measurements as other rounds, after the entire workload is prechecked.
snapshot_load
while read -r order _; do
    for ((i=0;i<${#variants[@]};i++)); do
        index=$(( (i + order + round) % ${#variants[@]} ))
        if (( (order + round) / ${#variants[@]} % 2 == 1 )); then
            index=$(( ${#variants[@]} - 1 - index ))
        fi
        v=${variants[index]}
        binary=$PWD/exe/lua-$v-o$order
        path=$run_dir/$order-$v
        (cd "$INPUTS/lua" && taskset -c "$BENCH_CPU" perf stat -x ';' --no-big-num -o "$path.perf" -e "$events" -- "$binary" "$workload.lua" > "$path.out")
        cmp "$path.out" "$INPUTS/ref/$workload-clang0.out"
        rm "$path.out"
    done
done < ../orders.txt
snapshot_load
