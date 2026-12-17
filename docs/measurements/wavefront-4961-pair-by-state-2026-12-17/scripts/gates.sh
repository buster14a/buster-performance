#!/usr/bin/env bash
# gates.sh: #5266's gates, one locked wf_bench run per cell. A/A (one binary under two names) on sqlite3.c and
# radbin_main.c three times each; then #5212's base and candidate on the seven corpora at three placements.
set -uo pipefail
DIR=~/buster-fast-bench/5266-claude
REPS="${REPS:-11}"
OUT="$DIR/out"
mkdir -p "$OUT/aa" "$OUT/cells" "$DIR/aa"
cp "$DIR/cand/buster-wf-cc-p0" "$DIR/aa/wfcc_x"
cp "$DIR/cand/buster-wf-cc-p0" "$DIR/aa/wfcc_y"
sha256sum "$DIR/aa/"* > "$OUT/aa/sha256.txt"
for try in 1 2 3; do
  for c in sqlite radbin; do
    "$DIR/pair.sh" "$DIR/bin/wf_bench" "$OUT/aa/${c}_try${try}.txt" "$REPS" "$c" "x_$c" "$DIR/aa/wfcc_x" "y_$c" "$DIR/aa/wfcc_y"
  done
done
for PAD in 0 1040 2096; do
  for c in sqlite shell raddbg radbin lnk lua musl; do
    "$DIR/pair.sh" "$DIR/bin/wf_bench" "$OUT/cells/p${PAD}_${c}.txt" "$REPS" "$c" "base_$c" "$DIR/base/buster-wf-cc-p$PAD" "cand_$c" "$DIR/cand/buster-wf-cc-p$PAD"
  done
done
echo "gates done"
