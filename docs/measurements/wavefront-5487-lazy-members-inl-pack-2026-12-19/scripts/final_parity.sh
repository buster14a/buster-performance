#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/5487-agy/scripts/common.sh"

rm -rf "$SHM_ROOT/parity_final"
mkdir -p "$SHM_ROOT/parity_final" "$W/parity"

for arm in base head; do
    for c in sqlite3 shell radbin lnk raddbg lua musl; do
        setup_corpus_vars "$c" "$arm"
        BIN="$W/bin/final_${arm}_buster-wf-cc-p0"
        if [ "$CORP_SINGLE" -eq 1 ]; then
            mkdir -p "$SHM_ROOT/parity_final/$arm"
            (cd "$CORP_CWD" && "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM_ROOT/parity_final/$arm/${c}.o")
            sha256sum "$SHM_ROOT/parity_final/$arm/${c}.o" | awk '{print $1 "  " "'"$c.o"'"}' > "$W/parity/final_${arm}_${c}.sha256"
        else
            mkdir -p "$SHM_ROOT/parity_final/$arm/$c"
            (cd "$SHM_ROOT/parity_final/$arm/$c" && "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
            (cd "$SHM_ROOT/parity_final/$arm/$c" && LC_ALL=C find . -maxdepth 1 -name '*.o' -printf '%f\n' | sort | xargs sha256sum) > "$W/parity/final_${arm}_${c}.sha256"
        fi
    done
done

tot=0
bad=0
for c in sqlite3 shell radbin lnk raddbg lua musl; do
    n=$(wc -l < "$W/parity/final_base_${c}.sha256")
    if diff -u "$W/parity/final_base_${c}.sha256" "$W/parity/final_head_${c}.sha256" > "$W/parity/final_diff_${c}.txt"; then
        echo "PARITY OK   $c ($n files)"
    else
        echo "PARITY DIFF $c ($n files)"
        head -n 20 "$W/parity/final_diff_${c}.txt"
        bad=$((bad + 1))
    fi
    tot=$((tot + n))
done
echo "=== FINAL PARITY SUMMARY: $tot objects checked, $bad corpora differed ==="
rm -rf "$SHM_ROOT/parity_final"
[ "$bad" -eq 0 ]
