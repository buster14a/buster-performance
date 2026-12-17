#!/usr/bin/env bash
# extra.sh: (1) main's wf_bench (one run per arm a round, rotating) on the same binaries, 7 rounds as #5212's record;
# (2) A/A controls: the two names swapped, and one file under both labels.
set -uo pipefail
DIR=~/buster-fast-bench/5266-claude
OUT="$DIR/out"
mkdir -p "$OUT/old" "$OUT/aa_swap" "$OUT/aa_same"
for PAD in 0 1040 2096; do
  for c in sqlite shell raddbg radbin lnk lua musl; do
    "$DIR/pair.sh" "$DIR/bin/wf_bench_main" "$OUT/old/p${PAD}_${c}.txt" 7 "$c" "base_$c" "$DIR/base/buster-wf-cc-p$PAD" "cand_$c" "$DIR/cand/buster-wf-cc-p$PAD"
  done
done
for try in 1 2 3; do
  for c in sqlite radbin; do
    "$DIR/pair.sh" "$DIR/bin/wf_bench" "$OUT/aa_swap/${c}_try${try}.txt" 11 "$c" "y_$c" "$DIR/aa/wfcc_y" "x_$c" "$DIR/aa/wfcc_x"
    "$DIR/pair.sh" "$DIR/bin/wf_bench" "$OUT/aa_same/${c}_try${try}.txt" 11 "$c" "x1_$c" "$DIR/aa/wfcc_x" "x2_$c" "$DIR/aa/wfcc_x"
  done
done
echo "extra done" > "$OUT/STATUS_EXTRA"
