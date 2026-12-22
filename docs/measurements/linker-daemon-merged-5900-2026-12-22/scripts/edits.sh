#!/bin/bash
# edits.sh HOLD ROUNDS REPEATS: the daemon's edits of every input, main's build and this branch's at one offset of the code, in
# REPEATS pairs of fresh daemons an edit. Run it under exclusive.sh.
D=$HOME/buster-fast-bench/5900-claude; R=$D/results/edits-$1; mkdir -p $R; bash $D/scripts/lines.sh $D/lines
for r in $(seq $3); do for input in synth_o synth_g buster_self synthcpp_o synthcpp_g; do
    bash $D/scripts/run.sh $D/base-16 $D/head-16 $D/lines/line-$input $D/v/$input $input $2 $r $R/$input-$r.tsv $(ls $D/v/$input) >> $R/check.txt 2>&1; echo "$input $r exit $?" >> $R/check.txt
done; done
