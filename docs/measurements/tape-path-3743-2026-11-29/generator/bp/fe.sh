#!/bin/bash
# fe.sh NAME...: the generator alone (gen/bin/gen-NAME on the preprocessed stream, 100 compiles): front-end and
# cache events of the whole process by perf stat, two groups of six, each a hold.
G=~/buster-fast-bench/3743-claude/gen
cd $G
for name in "$@"; do
  out=results/fe-$name.txt; : > $out
  ./lock.sh "front-end events $name a" perf stat -x, -e cycles:u,instructions:u,ex_ret_brn_misp:u,ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u,de_no_dispatch_per_slot.no_ops_from_frontend:u taskset -c 2 bin/gen-$name sqlite3.i --repeat 100 --quiet 2>&1 | grep -E "^[0-9]" | awk -F, '{printf "%s %.0f\n", $3, $1 / 100}' >> $out
  ./lock.sh "front-end events $name b" perf stat -x, -e de_src_op_disp.op_cache:u,de_src_op_disp.x86_decoder:u,ic_cache_fill_l2:u,ic_cache_fill_sys:u,de_no_dispatch_per_slot.backend_stalls:u,ls_bad_status2.stli_other:u taskset -c 2 bin/gen-$name sqlite3.i --repeat 100 --quiet 2>&1 | grep -E "^[0-9]" | awk -F, '{printf "%s %.0f\n", $3, $1 / 100}' >> $out
  ./lock.sh "front-end events $name c" perf stat -x, -e ls_dmnd_fills_from_sys.all:u,ls_dmnd_fills_from_sys.local_ccx:u,ls_stlf:u,ls_dispatch.ld_dispatch:u,ls_dispatch.store_dispatch:u,bp_l2_btb_correct:u taskset -c 2 bin/gen-$name sqlite3.i --repeat 100 --quiet 2>&1 | grep -E "^[0-9]" | awk -F, '{printf "%s %.0f\n", $3, $1 / 100}' >> $out
done
touch results/fe.done
