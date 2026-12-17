#!/usr/bin/env bash
# aa31.sh: the A/A gate with 31 counted rounds (the guide's example), both copy pairs, three times in a row each.
set -uo pipefail
DIR=~/buster-fast-bench/5266-claude
while [ ! -e "$DIR/out/STATUS_ORIG" ]; do sleep 5; done
OUT="$DIR/out/aa31"
mkdir -p "$OUT"
sha256sum "$DIR"/aa/wfcc_* > "$OUT/sha256.txt"
for pair in xy pq; do
  a="${pair:0:1}"; b="${pair:1:1}"
  for try in 1 2 3; do
    for c in sqlite radbin; do
      "$DIR/pair.sh" "$DIR/bin/wf_bench" "$OUT/${pair}_${c}_try${try}.txt" 31 "$c" "${a}_$c" "$DIR/aa/wfcc_$a" "${b}_$c" "$DIR/aa/wfcc_$b"
    done
  done
done
echo "aa31 done" > "$DIR/out/STATUS_AA31"
