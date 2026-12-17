#!/usr/bin/env bash
# aa2.sh: the A/A gate again with fresh, unshared copies (cp --reflink=never, synced), three times in a row.
set -uo pipefail
DIR=~/buster-fast-bench/5266-claude
OUT="$DIR/out/aa2"
mkdir -p "$OUT"
cp --reflink=never "$DIR/cand/buster-wf-cc-p0" "$DIR/aa/wfcc_p"
cp --reflink=never "$DIR/cand/buster-wf-cc-p0" "$DIR/aa/wfcc_q"
sync "$DIR/aa/wfcc_p" "$DIR/aa/wfcc_q"
sha256sum "$DIR/aa/wfcc_p" "$DIR/aa/wfcc_q" > "$OUT/sha256.txt"
for try in 1 2 3; do
  for c in sqlite radbin; do
    "$DIR/pair.sh" "$DIR/bin/wf_bench" "$OUT/${c}_try${try}.txt" 11 "$c" "p_$c" "$DIR/aa/wfcc_p" "q_$c" "$DIR/aa/wfcc_q"
  done
done
echo "aa2 done" > "$DIR/out/STATUS_AA2"
