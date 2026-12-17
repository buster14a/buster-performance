#!/usr/bin/env bash
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
echo "=== HOST ==="; uname -a; lscpu | grep -E "Model name|^CPU\(s\)|On-line|Off-line|L1d|L1i|L2|L3"
echo "=== COMPILER ==="; /home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang --version | head -2
echo "=== THP ==="; cat /sys/kernel/mm/transparent_hugepage/enabled /sys/kernel/mm/transparent_hugepage/defrag /sys/kernel/mm/transparent_hugepage/shmem_enabled
for d in /sys/kernel/mm/transparent_hugepage/hugepages-*; do echo "$(basename $d): $(cat $d/enabled 2>/dev/null)"; done
echo "=== KERNEL KNOBS ==="; echo "perf_event_paranoid $(cat /proc/sys/kernel/perf_event_paranoid) kptr_restrict $(cat /proc/sys/kernel/kptr_restrict)"; cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor; mount | grep -E " /dev/shm | /tmp "
echo "=== SOURCE ==="; echo "buster main c4a534a185ea4eca1fbf01f8c434d9a0bfcb1151 (git archive of src/buster tools/wavefront tests/wavefront)"
echo "=== BINARY SHA256 ==="; sha256sum "$DIR"/base/buster-wf-cc-p0 "$DIR"/base/buster-wf-cc-p1040 "$DIR"/base/buster-wf-cc-p2096 "$DIR"/base/buster-wf "$DIR"/skip/skipbench "$DIR"/skip/buster-wf-dump
echo "=== nm base p0 ==="; nm -S "$DIR/base/buster-wf-cc-p0" | grep -E " (wf_eval_expr|wf_lower_function_body_fast|wf_lex_tile_core|wf_pp_expand_raw_to_tile|wf_encode_flush|wf_warp_inactive_if|wf_cc_start|wf_text_pad)$"
echo "=== CORPORA ==="; sha256sum /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/shell.c ~/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger/src/raddbg/raddbg_main.c; wc -l ~/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list ~/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list
echo "=== SEGMENT DUMPS ==="; sha256sum "$DIR"/skip/*.seg; ls -la "$DIR"/skip/*.seg
