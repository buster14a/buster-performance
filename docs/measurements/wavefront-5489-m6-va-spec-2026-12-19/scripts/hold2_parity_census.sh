#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/5489-m6-agy/scripts/common.sh"

rm -rf "$SHM_ROOT/out_base" "$SHM_ROOT/out_head"
mkdir -p "$SHM_ROOT/out_base"/{lua,musl} "$SHM_ROOT/out_head"/{lua,musl}

BASE_CC="$W/bin/base_buster-wf-cc-p0"
HEAD_CC="$W/bin/head_buster-wf-cc-p0"
BASE_WF="$W/bin/base_buster-wf"
HEAD_WF="$W/bin/head_buster-wf"

TOTAL_OK=0
TOTAL_FAIL=0
PARITY_LOG="$W/parity/parity_1374.txt"
: > "$PARITY_LOG"

for c in sqlite3 shell lua musl radbin lnk raddbg; do
    setup_corpus_vars "$c" base
    if [ "$CORP_SINGLE" -eq 1 ]; then
        # Compile base and head back-to-back; retry once if __TIME__ straddled a second boundary
        ok=0
        for try in 1 2 3; do
            # Wait for start of a fresh wall-clock second on retry so __TIME__ matches
            if [ "$try" -gt 1 ]; then
                t0=$(date +%s)
                while [ "$(date +%s)" = "$t0" ]; do :; done
            fi
            (cd "$CORP_CWD" && taskset -c 2 "$BASE_CC" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM_ROOT/out_base/${c}.o")
            (cd "$CORP_CWD" && taskset -c 2 "$HEAD_CC" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM_ROOT/out_head/${c}.o")
            hb=$(sha256sum "$SHM_ROOT/out_base/${c}.o" | awk '{print $1}')
            hh=$(sha256sum "$SHM_ROOT/out_head/${c}.o" | awk '{print $1}')
            if [ "$hb" = "$hh" ]; then
                echo "EXACT $c (1/1, try=$try) sha256=$hh" | tee -a "$PARITY_LOG"
                TOTAL_OK=$((TOTAL_OK + 1))
                ok=1
                break
            fi
        done
        if [ "$ok" -eq 0 ]; then
            echo "DIFF  $c base=$hb head=$hh" | tee -a "$PARITY_LOG"
            TOTAL_FAIL=$((TOTAL_FAIL + 1))
        fi
    else
        # Batch compile all units into separate out dirs
        (cd "$SHM_ROOT/out_base/$c" && taskset -c 2 "$BASE_CC" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        (cd "$SHM_ROOT/out_head/$c" && taskset -c 2 "$HEAD_CC" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        (cd "$SHM_ROOT/out_base/$c" && sha256sum *.o | sort -k2) > "$W/parity/sha256_base_${c}.txt"
        (cd "$SHM_ROOT/out_head/$c" && sha256sum *.o | sort -k2) > "$W/parity/sha256_head_${c}.txt"
        n_files=$(wc -l < "$W/parity/sha256_head_${c}.txt")
        n_expected=${#CORP_FILES[@]}
        if diff -u "$W/parity/sha256_base_${c}.txt" "$W/parity/sha256_head_${c}.txt" > "$W/parity/diff_${c}.txt"; then
            echo "EXACT $c ($n_files/$n_expected .o files)" | tee -a "$PARITY_LOG"
            TOTAL_OK=$((TOTAL_OK + n_files))
        else
            echo "DIFF  $c (see diff_${c}.txt)" | tee -a "$PARITY_LOG"
            head -n 30 "$W/parity/diff_${c}.txt"
            TOTAL_FAIL=$((TOTAL_FAIL + 1))
        fi
    fi
done

echo "PARITY_SUMMARY: exact=$TOTAL_OK fail=$TOTAL_FAIL" | tee -a "$PARITY_LOG"
[ "$TOTAL_FAIL" -eq 0 ]

echo "=== CENSUS BASE vs HEAD ==="
for c in sqlite3 shell lua musl radbin lnk raddbg; do
    for arm in base head; do
        setup_corpus_vars "$c" "$arm"
        bin="$W/bin/${arm}_buster-wf"
        out="$W/parity/census_${c}_${arm}.txt"
        js="$W/parity/census_${c}_${arm}.json"
        if [ "$CORP_SINGLE" -eq 1 ]; then
            (cd "$CORP_CWD" && taskset -c 2 "$bin" --census --census-json "$js" --no-write "${CORP_FLAGS[@]}" "${CORP_FILES[@]}") > "$out" 2>&1
        else
            (cd "$SHM_ROOT/out_${arm}/$c" && taskset -c 2 "$bin" --census --census-json "$js" --no-write "${CORP_FLAGS[@]}" "${CORP_FILES[@]}") > "$out" 2>&1
        fi
    done
    echo "--- $c ---"
    echo -n "  base: "; grep -E 'by_plan:' "$W/parity/census_${c}_base.txt" || true
    echo -n "  head: "; grep -E 'by_plan:' "$W/parity/census_${c}_head.txt" || true
done
