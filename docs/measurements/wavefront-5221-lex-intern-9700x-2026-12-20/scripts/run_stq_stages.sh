#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/5221-neon/scripts/common.sh"

mkdir -p "$ROOT/results/stq_stages" "$ROOT/logs/stq_stages" "$OUT_TMP"

run_one_stage() {
    local variant="$1"
    local pad="$2"
    local corpus="$3"
    local reps="$4"
    local out_txt="$ROOT/results/stq_stages/${variant}_p${pad}_${corpus}.txt"
    local logf="$ROOT/logs/stq_stages/${variant}_p${pad}_${corpus}.log"
    : > "$logf"

    run_locked "Wavefront #5221 9700X perf-stages ${variant}-p${pad} ${corpus}" 120 "$logf" bash -c "
set -euo pipefail
source \"\$HOME/buster-fast-bench/5221-neon/scripts/common.sh\"
log_host_snap \"before_${variant}_p${pad}_${corpus}\" \"$logf\"
setup_corpus_vars \"$corpus\"
cd \"\$CORP_CWD\"
taskset -c 2 \"\$ROOT/bin/buster-wf-stq-${variant}-p${pad}\" --perf-stages \"$reps\" \"\${CORP_FILES[0]}\" \"$OUT_TMP/${variant}_p${pad}_${corpus}.o\" \"\${CORP_FLAGS[@]}\" > \"$out_txt\"
log_host_snap \"after_${variant}_p${pad}_${corpus}\" \"$logf\"
"
}

# Step 3: Stock 9bd9f8e99 5-pass zero-multiplex --perf-stages across all 5 real single/unity corpora + 2 synthetic dense fixtures
for spec in "sqlite3:15" "shell:25" "radbin:15" "lnk:15" "raddbg:8" "dense_punct:25" "mixed_density:25"; do
    c="${spec%%:*}"
    r="${spec##*:}"
    run_one_stage stock 0 "$c" "$r"
done

echo "=== SUMMARY PASS 4 (STQ STALLS) ON STOCK p0 ==="
for c in sqlite3 shell radbin lnk raddbg dense_punct mixed_density; do
    echo "--- $c ---"
    grep -E "uninstrumented_ref|min_running|^LEX |^INTERN |^PP |^SUM_STAGES |Pass 4" "$ROOT/results/stq_stages/stock_p0_${c}.txt"
done
