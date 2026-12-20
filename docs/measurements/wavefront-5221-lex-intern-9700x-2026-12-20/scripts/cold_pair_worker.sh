#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/5221-neon/scripts/common.sh"

corpus="$1"
pad="$2"
reps="$3"
logf="$4"
COLD_CSV="$ROOT/results/cold_cc/cold_perf_stat.tsv"

log_host_snap "before_cold_${corpus}_p${pad}" "$logf"
setup_corpus_vars "$corpus"
mkdir -p "$OUT_TMP/cold_${corpus}"

run_one_perf() {
    local v="$1"
    local evset="$2"
    local rep="$3"
    local bin="$ROOT/bin/buster-wf-cc-${v}-p${pad}"
    local evs=""
    if [[ $evset == 1 ]]; then
        evs="cycles:u,instructions:u,branches:u,branch-misses:u"
    else
        evs="cycles:u,r04ae:u,r0229:u,r0224:u"
    fi
    local tmpf="$OUT_TMP/perf_${corpus}.csv"
    if [[ $CORP_SINGLE == 1 ]]; then
        (cd "$CORP_CWD" && taskset -c 2 perf stat -x, -o "$tmpf" -e "$evs" -- "$bin" "${CORP_FLAGS[@]}" "${CORP_FILES[0]}" -o "$OUT_TMP/cold_${corpus}/out.o")
    else
        (cd "$OUT_TMP/cold_${corpus}" && taskset -c 2 perf stat -x, -o "$tmpf" -e "$evs" -- "$bin" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    fi
    python3 "$ROOT/scripts/parse_perf_csv.py" "$tmpf" "$corpus" "$pad" "$v" "$evset" "$rep" >> "$COLD_CSV"
}

# Warm page cache once
if [[ $CORP_SINGLE == 1 ]]; then
    (cd "$CORP_CWD" && taskset -c 2 "$ROOT/bin/buster-wf-cc-stock-p${pad}" "${CORP_FLAGS[@]}" "${CORP_FILES[0]}" -o "$OUT_TMP/cold_${corpus}/out.o")
else
    (cd "$OUT_TMP/cold_${corpus}" && taskset -c 2 "$ROOT/bin/buster-wf-cc-stock-p${pad}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
fi

for evset in 1 2; do
    for r in $(seq 1 "$reps"); do
        if (( r % 2 == 1 )); then
            run_one_perf stock "$evset" "$r"
            run_one_perf guard16 "$evset" "$r"
        else
            run_one_perf guard16 "$evset" "$r"
            run_one_perf stock "$evset" "$r"
        fi
    done
done

rm -rf "$OUT_TMP/cold_${corpus}" "$OUT_TMP/perf_${corpus}.csv"
log_host_snap "after_cold_${corpus}_p${pad}" "$logf"
