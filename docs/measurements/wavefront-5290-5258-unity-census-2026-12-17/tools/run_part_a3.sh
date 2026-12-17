#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5290-5258/common.sh

# Helper: extract IN_PATH and FLAGS for buster-wf-shardtime --bench-warm
run_warm_one() {
    local mode="$1"
    local name="$2"
    source "$ROOT/workloads.sh"
    local n=${#args[@]}
    local in_path="${args[$((n-1))]}"
    local flags=("${args[@]:0:$((n-1))}")
    local out_tsv="$ROOT/part_a/out/time_warm_${name}_${mode}.tsv"
    local out_o="/dev/shm/c5290_warm_${name}_${mode}.o"
    rm -f "$out_tsv" "$out_o"
    echo ">>> WARM $name ($mode) <<<"
    run_locked_cpu2 bash -ec '
        wdir="$1"; mode="$2"; out_tsv="$3"; bin="$4"; in_path="$5"; out_o="$6"
        shift 6
        cd "$wdir"
        WF_SHARD_MODE="$mode" WF_SHARD_TIME_OUT="$out_tsv" WF_SHARD_SKIP_FIRST=1 \
            "$bin" --bench-warm 5 "$in_path" "$out_o" "$@"
        rm -f "$out_o"
    ' -- "$wdir" "$mode" "$out_tsv" "$ROOT/bin/buster-wf-shardtime" "$in_path" "$out_o" "${flags[@]}"
}

run_cold_one() {
    local mode="$1"
    local name="$2"
    source "$ROOT/workloads.sh"
    local out_tsv="$ROOT/part_a/out/time_cold_${name}_${mode}.tsv"
    local out_o="/dev/shm/c5290_cold_${name}_${mode}.o"
    rm -f "$out_tsv" "$out_o"
    echo ">>> COLD $name ($mode) <<<"
    run_locked_cpu2 bash -ec '
        wdir="$1"; mode="$2"; out_tsv="$3"; bin="$4"; out_o="$5"
        shift 5
        cd "$wdir"
        # 1 untimed warmup for page-cache consistency (same as wf_bench)
        rm -f "$out_o"
        WF_SHARD_MODE="$mode" WF_SHARD_TIME_OUT="" "$bin" -c "$@" -o "$out_o"
        for rep in 0 1 2 3 4; do
            rm -f "$out_o"
            WF_SHARD_MODE="$mode" WF_SHARD_TIME_OUT="$out_tsv" WF_SHARD_REP="$rep" \
                "$bin" -c "$@" -o "$out_o"
        done
        rm -f "$out_o"
    ' -- "$wdir" "$mode" "$out_tsv" "$ROOT/bin/buster-wf-cc-shardtime" "$out_o" "${args[@]}"
}

for mode in top leaf; do
    for name in raddbg radbin lnk sqlite3; do
        # sqlite3 has 0 .c shards so leaf == top; run both for symmetry (takes <0.2s)
        run_warm_one "$mode" "$name"
        run_cold_one "$mode" "$name"
    done
done
echo "ALL PART A3 WARM & COLD TIMINGS COMPLETE!"
