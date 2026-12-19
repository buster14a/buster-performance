#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/5487-agy/scripts/common.sh"

mkdir -p "$SHM_ROOT/stages" "$W/logs"
echo "=== warm --perf-stages 5 $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
for c in raddbg lnk radbin sqlite3; do
    echo ">>> CORPUS=$c"
    for arm in base head; do
        setup_corpus_vars "$c" "$arm"
        echo "--- arm=$arm ---"
        (cd "$CORP_CWD" && taskset -c 2 "$W/bin/final_${arm}_buster-wf" --perf-stages 5 "${CORP_FILES[0]}" "$SHM_ROOT/stages/${arm}_${c}.o" "${CORP_FLAGS[@]}")
    done
done
rm -rf "$SHM_ROOT/stages"
