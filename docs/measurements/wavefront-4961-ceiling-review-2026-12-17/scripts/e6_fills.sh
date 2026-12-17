#!/usr/bin/env bash
# Data-cache fill sources of a whole cold compile, 4 events a pass. Usage: e6_fills.sh CORPUS
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CC="${WFCC:-$DIR/base/buster-wf-cc-p0}"
OUT=/dev/shm/wf_e6_claude
rm -rf "$OUT"; mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
for c in "$@"; do
args_for "$c"
cd "$RUNDIR"
"$CC" "${ARGS[@]}"
echo "=== $c ==="
taskset -c 2 perf stat -r 7 -e ls_dmnd_fills_from_sys.local_l2:u -e ls_dmnd_fills_from_sys.local_ccx:u -e ls_dmnd_fills_from_sys.dram_io_near:u -e ls_dmnd_fills_from_sys.local_all:u -- "$CC" "${ARGS[@]}" 2>&1 | grep -E "fills|elapsed" || true
taskset -c 2 perf stat -r 7 -e ls_any_fills_from_sys.local_l2:u -e ls_any_fills_from_sys.local_ccx:u -e ls_any_fills_from_sys.dram_io_near:u -e l2_cache_req_stat.ls_rd_blk_c:u -- "$CC" "${ARGS[@]}" 2>&1 | grep -E "fills|l2_cache|elapsed" || true
taskset -c 2 perf stat -r 7 -e bp_l1_tlb_miss_l2_tlb_miss.all:u -e ls_l1_d_tlb_miss.all_l2_miss:u -e bp_l1_tlb_miss_l2_tlb_hit:u -e ls_l1_d_tlb_miss.all:u -- "$CC" "${ARGS[@]}" 2>&1 | grep -E "tlb|elapsed" || true
done
