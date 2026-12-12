#!/usr/bin/env bash
set -uo pipefail
BASE="$HOME/buster-fast-bench/wf-review-claude"
cd "$BASE/results"
perf script -i m2/cyc.data -F ip 2>/dev/null | awk '{print $1}' > m2/cyc-ips.txt
perf script -i m2/ic.data -F ip 2>/dev/null | awk '{print $1}' > m2/ic-ips.txt
perf script -i m2/br.data -F ip 2>/dev/null | awk '{print $1}' > m2/br-ips.txt
wc -l m2/*-ips.txt
readelf -SW "$BASE/bin/buster-wf" | grep -E "^\s+\[" | head -40
readelf -lW "$BASE/bin/buster-wf" | grep -E "LOAD|Type" | head
nm -n "$BASE/bin/buster-wf" | grep -iE " t (wf_lower_function|wf_encode_flush|wf_lex_tile|wf_structure_tile|wf_intern_batch_t0|wf_lower_tile|wf_pp_expand_tile|wf_lower_expr_complex|wf_lower_function_body_fast)$"
echo M4_DONE
