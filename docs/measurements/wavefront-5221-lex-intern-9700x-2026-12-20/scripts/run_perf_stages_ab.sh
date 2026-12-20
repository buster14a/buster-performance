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

# Full 3-placement (p0, p1040, p2080) stock vs guard16 vs masked16 on sqlite3 & raddbg
# (stock p0 already ran in Step 3; re-run interleaved pairs for p1040, p2080 and guard16/masked16 p0)
for pad in 0 1040 2080; do
    for v in stock guard16 masked16; do
        if [[ $pad == 0 && $v == stock ]]; then continue; fi
        run_one_stage "$v" "$pad" sqlite3 15
    done
done
for pad in 0 1040 2080; do
    for v in stock guard16 masked16; do
        if [[ $pad == 0 && $v == stock ]]; then continue; fi
        run_one_stage "$v" "$pad" raddbg 8
    done
done
# Also guard16 at p0 on shell, radbin, lnk, dense_punct, mixed_density
for spec in "shell:25" "radbin:15" "lnk:15" "dense_punct:25" "mixed_density:25"; do
    c="${spec%%:*}"
    r="${spec##*:}"
    run_one_stage guard16 0 "$c" "$r"
done
echo "PERF_STAGES_AB_DONE"
