#!/bin/bash
# The gate's holds, one after another, each its own hold of the lock: the head build's test-inflate on the 9700X, the
# links (one lane under perf stat, default lanes by --time), and the decoder census of base against head.
S=$HOME/buster-fast-bench/inflate-census-claude/steps
cd $S || exit 1
scripts/hold.sh test-head bin/compiler-head test-inflate
for input in self sqlite; do
    scripts/hold.sh link-$input-1 scripts/link.sh $input 1 21
    scripts/hold.sh link-$input-all scripts/link.sh $input all 21
done
scripts/hold.sh wall scripts/wall.sh 15
scripts/hold.sh ab7 scripts/ab.sh ab7 3 base head
echo "gate done" > results/gate.log
