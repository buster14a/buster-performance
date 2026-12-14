#!/bin/bash
# diag.sh NAME: where the fused compile's events fall, by stage and by the generator's functions: each group one perf
# record of 100 compiles (a hold), each event's count a compile split by symbol prefix as prof.sh splits cycles.
G=~/buster-fast-bench/3743-claude/gen; W=~/buster-fast-bench/3743-claude/int
name=$1
out=$G/results/diag-$name.txt
: > $out
group()
{
    tag=$1; shift
    ev=$(IFS=,; echo "$*")
    $G/lock.sh "diag $name $tag" perf record -q -e "$ev" -o /dev/shm/3743-gen-diag-$tag.data $W/run.sh $name --repeat 100 -o /dev/shm/3743-gen-diag.o > $G/results/diag-$name-$tag.log 2>&1
    perf report -i /dev/shm/3743-gen-diag-$tag.data --no-children --stdio --sort symbol 2>/dev/null | awk -v tag=$tag '
        function flush() { if (ev != "") { printf "%-52s a compile: all %10.0f  generator %10.0f  front %10.0f  other %8.0f | generator:", ev, total / 100, total * g / 10000, total * f / 10000, total * o / 10000; for (i = 1; i <= n && i <= 7; i++) printf " %s %.0f;", names[i], total * shares[i] / 10000; printf "\n" } }
        /^# Samples:/ { flush(); ev = $NF; gsub(/\x27/, "", ev); g = 0; f = 0; o = 0; n = 0; total = 0 }
        /^# Event count/ { total = $NF }
        /^ +[0-9.]+%/ { p = $1; sub("%", "", p); s = $3; if (s ~ /^front_/ || s ~ /^tape_intern/ || s ~ /^tape_ident/ || s == "tape_refill" || s == "tape_cc_refill") f += p; else if (s ~ /^tape_/) { g += p; n++; names[n] = s; shares[n] = p } else o += p }
        END { flush() }' >> $out
    rm -f /dev/shm/3743-gen-diag-$tag.data /dev/shm/3743-gen-diag.o
}
group a cycles/period=2000003/u ex_ret_brn_misp/period=20011/u ls_bad_status2.stli_other/period=10007/u ls_dmnd_fills_from_sys.all/period=10007/u ls_l1_d_tlb_miss.all/period=2003/u de_no_dispatch_per_slot.no_ops_from_frontend/period=5000011/u
group b ls_dispatch.ld_dispatch/period=2000003/u ls_dispatch.store_dispatch/period=1000003/u ls_stlf/period=500009/u ex_ret_brn_ind_misp/period=5003/u ex_ret_near_ret_mispred/period=503/u de_no_dispatch_per_slot.backend_stalls/period=2000003/u
group c bp_de_redirect/period=1009/u bp_l2_btb_correct/period=10007/u bp_redirects.resync/period=503/u op_cache_hit_miss.op_cache_miss/period=100003/u ic_tag_hit_miss.instruction_cache_miss/period=50021/u ls_dmnd_fills_from_sys.local_ccx/period=2003/u
group d de_dispatch_stall_cycle_dynamic_tokens_part2.retq/period=1009/u de_dispatch_stall_cycle_dynamic_tokens_part1.load_queue_rsrc_stall/period=5003/u de_dispatch_stall_cycle_dynamic_tokens_part2.ex_flush_recovery/period=5003/u ex_ret_ops/period=5000011/u ls_l1_d_tlb_miss.all_l2_miss/period=503/u ex_ret_instr/period=5000011/u
group e de_src_op_disp.op_cache/period=5000011/u de_src_op_disp.x86_decoder/period=2000003/u ic_cache_fill_l2/period=20011/u ic_cache_fill_sys/period=2003/u bp_l1_tlb_miss_l2_tlb_hit/period=1009/u de_op_queue_empty/period=2000003/u
touch $G/results/diag-$name.done
