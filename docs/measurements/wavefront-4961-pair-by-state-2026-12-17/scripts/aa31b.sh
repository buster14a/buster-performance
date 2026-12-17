#!/usr/bin/env bash
# aa31b.sh: radbin_main.c's A/A controls at 31 rounds: the copies swapped (y first), and one file under both labels.
set -uo pipefail
DIR=~/buster-fast-bench/5266-claude
OUT="$DIR/out/aa31"
for try in 1 2 3; do
  "$DIR/pair.sh" "$DIR/bin/wf_bench" "$OUT/yx_radbin_try${try}.txt" 31 radbin y_radbin "$DIR/aa/wfcc_y" x_radbin "$DIR/aa/wfcc_x"
  "$DIR/pair.sh" "$DIR/bin/wf_bench" "$OUT/xx_radbin_try${try}.txt" 31 radbin x1_radbin "$DIR/aa/wfcc_x" x2_radbin "$DIR/aa/wfcc_x"
done
echo "aa31b done" > "$DIR/out/STATUS_AA31B"
