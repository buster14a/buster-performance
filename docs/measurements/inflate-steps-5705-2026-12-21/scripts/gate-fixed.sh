#!/bin/bash
# The review's fix (fixed.patch: a match from before the output's start is refused before anything is loaded or
# stored), each its own hold of the lock: its build on the tree as head left it, its test-inflate, and the links of
# base (main) against it, as gate.sh ran them for head.
S=$HOME/buster-fast-bench/inflate-census-claude/steps
cd $S || exit 1
HOLD_SECONDS=900 scripts/hold.sh build-fixed scripts/build-arms.sh fixed $S/scripts/fixed.patch
grep -q "build exit 0" results/build-fixed.log || { echo "gate-fixed: build failed" > results/gate-fixed.log; exit 1; }
scripts/hold.sh test-fixed bin/compiler-fixed test-inflate
for input in self sqlite; do
    scripts/hold.sh link-$input-1-fixed scripts/link.sh $input 1 21 fixed
done
scripts/hold.sh wall-fixed scripts/wall.sh 15 fixed
echo "gate-fixed done" > results/gate-fixed.log
