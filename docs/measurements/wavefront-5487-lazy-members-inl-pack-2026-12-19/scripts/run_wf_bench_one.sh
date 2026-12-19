#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/5487-agy/scripts/common.sh"

c="$1"
reps="${2:-25}"
mkdir -p "$SHM_ROOT/out_final_base" "$SHM_ROOT/out_final_head" "$SHM_ROOT/out_pair/$c"

echo "=== wf_bench 3-placement corpus=$c reps=$reps $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
echo "loadavg_before=$(cat /proc/loadavg)"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6

for pad in 0 1040 2096; do
    setup_corpus_vars "$c" final_base
    BASE_BIN="$W/bin/final_base_buster-wf-cc-p${pad}"
    HEAD_BIN="$W/bin/final_head_buster-wf-cc-p${pad}"
    RAW="$W/raw/pair_${c}_p${pad}.raw"
    LOG="$W/raw/pair_${c}_p${pad}.txt"
    echo "--- $c pad=$pad ---"
    if [ "$CORP_SINGLE" -eq 1 ]; then
        "$W/bin/wf_bench" --cpu 2 --reps "$reps" --repeat 2 --bytes "$CORP_BYTES" \
            -C "$CORP_CWD" --raw "$RAW" --pair -- \
            base "$BASE_BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM_ROOT/out_final_base/${c}.o" \
            ::: \
            head "$HEAD_BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM_ROOT/out_final_head/${c}.o" \
            | tee "$LOG"
    else
        "$W/bin/wf_bench" --cpu 2 --reps "$reps" --repeat 2 --bytes "$CORP_BYTES" \
            -C "$SHM_ROOT/out_pair/$c" --raw "$RAW" --pair -- \
            base "$BASE_BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" \
            ::: \
            head "$HEAD_BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" \
            | tee "$LOG"
    fi
done

echo "loadavg_after=$(cat /proc/loadavg)"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
