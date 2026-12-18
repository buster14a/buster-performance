#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh

mkdir -p "$OUT/part_b"

# 1. Generate & build disposable src_b probe
python3 "$ROOT/scripts/make_probe_b.py" "$SRC" "$ROOT/src_b"
run_locked "b_build_probe" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
build_wf_cc_variant "$ROOT/src_b" "$BIN/b_probe" "" 0
'

# 2. Verify 100% SHA-256 .o parity across all 7 corpora
run_locked "b_parity" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
verify_o_parity_all7 "$BIN/stock/buster-wf-cc-p0" "$BIN/b_probe/buster-wf-cc" "b_probe"
' | tee "$OUT/part_b/parity.txt"

# 3. Run Part B probe across all 7 corpora
run_locked "b_run_probe_all7" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
tmp="/dev/shm/wf_b_probe_$$"
mkdir -p "$tmp"
> "$OUT/part_b/b_probe_all7.txt"
for c in sqlite3 shell lua33 musl1336 radbin lnk raddbg; do
    echo "=== CORPUS $c ===" >> "$OUT/part_b/b_probe_all7.txt"
    compile_corpus_one "$BIN/b_probe/buster-wf-cc" "$c" "$tmp/$c" 2>> "$OUT/part_b/b_probe_all7.txt"
done
rm -rf "$tmp"
'
cat "$OUT/part_b/b_probe_all7.txt"

# 4. Also capture stock --perf-stages 5 on shell (we already have sqlite3, raddbg, radbin, lnk from Part A1!)
#    and representative lua unit (lvm.c)
run_locked "b_stages_shell" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
tmp="/dev/shm/wf_b_stg_shell"
mkdir -p "$tmp"
taskset -c 2 "$BIN/stock/buster-wf" --perf-stages 5 "$CORPUS/sqlite/shell.c" "$tmp/o.o" "-I$CORPUS/sqlite" > "$OUT/part_b/stages_stock_shell.txt"
rm -rf "$tmp"
'

# 5. Build and run wf_struct_micro on CPU 2 for exact per-call fixed/tail/cold overhead of wf_structure_tile
run_locked "b_build_micro" "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -I"$SRC/src" \
    "$ROOT/scripts/wf_struct_micro.c" -o "$BIN/wf_struct_micro" -lm

run_locked "b_run_micro" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
taskset -c 2 "$BIN/wf_struct_micro" | tee "$OUT/part_b/struct_micro.tsv"
'

echo "PART_B_COMPLETE"
