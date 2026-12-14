#!/usr/bin/env bash
set -uo pipefail
BASE="$HOME/buster-fast-bench/wf-review-claude"
WF="$BASE/bin/buster-wf"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
SQL="$CORPUS/sqlite/sqlite3.c"
SHM=$(mktemp -d /dev/shm/claude-wfrev.XXXXXX)
OUT="$BASE/results/m2"; mkdir -p "$OUT"
trap 'rm -rf "$SHM"' EXIT
date -u +%FT%TZ; cat /proc/loadavg
ARGS=(--bench-warm 30 "$SQL" "$SHM/w.o" -I"$CORPUS/sqlite")
echo "== counters warm 30 (+1 warmup => /31)"
taskset -c 2 perf stat -e cycles:u,instructions:u,branches:u,branch-misses:u,ic_cache_fill_l2:u,ic_cache_fill_sys:u -- "$WF" "${ARGS[@]}" 2>&1 | grep -E "^\s+[0-9]|bench|breakdown"
taskset -c 2 perf stat -e cycles:u,L1-icache-load-misses:u,L1-dcache-load-misses:u,l2_cache_req_stat.ic_dc_miss_in_l2:u,dTLB-load-misses:u,iTLB-load-misses:u -- "$WF" "${ARGS[@]}" 2>&1 | grep -E "^\s+[0-9]"
taskset -c 2 perf stat -e cycles:u,de_src_op_disp.decoder:u,de_src_op_disp.op_cache:u,de_src_op_disp.loop_buffer:u,op_cache_hit_miss.op_cache_miss:u,ex_ret_ops:u -- "$WF" "${ARGS[@]}" 2>&1 | grep -E "^\s+[0-9]"
taskset -c 2 perf stat -e cycles:u,ex_ret_brn:u,ex_ret_brn_misp:u,ex_ret_cond:u,ex_ret_msprd_brnch_instr_dir_msmtch:u,ex_ret_ind_brch_instr:u,ex_ret_brn_ind_misp:u -- "$WF" "${ARGS[@]}" 2>&1 | grep -E "^\s+[0-9]"
taskset -c 2 perf stat -e cycles:u,ls_bad_status2.stli_other:u,ls_stlf:u,ls_dispatch.ld_st_dispatch:u,ex_ret_near_ret_mispred:u,bp_l1_btb_correct:u,bp_l2_btb_correct:u -- "$WF" "${ARGS[@]}" 2>&1 | grep -E "^\s+[0-9]"
echo "== record cycles:u"
taskset -c 2 perf record -q -e cycles:u -c 20011 -o "$SHM/cyc.data" -- "$WF" "${ARGS[@]}" > /dev/null 2>&1
perf report -i "$SHM/cyc.data" --stdio --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -70 > "$OUT/cycles.txt"
echo "== record brmisp"
taskset -c 2 perf record -q -e ex_ret_brn_misp:u -c 1009 -o "$SHM/br.data" -- "$WF" "${ARGS[@]}" > /dev/null 2>&1
perf report -i "$SHM/br.data" --stdio --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -60 > "$OUT/brmisp.txt"
echo "== record l1i"
taskset -c 2 perf record -q -e ic_cache_fill_l2:u -c 2003 -o "$SHM/ic.data" -- "$WF" "${ARGS[@]}" > /dev/null 2>&1
perf report -i "$SHM/ic.data" --stdio --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -60 > "$OUT/l1i.txt"
cp "$SHM/cyc.data" "$OUT/cyc.data"; cp "$SHM/br.data" "$OUT/br.data"; cp "$SHM/ic.data" "$OUT/ic.data"
echo "== sections"
readelf -SW "$WF" | grep -E "\.text|wf_" 
nm -nS --size-sort "$WF" | grep -i " t " | tail -60 > "$OUT/sizes.txt"
cat /proc/loadavg
echo M2_DONE
