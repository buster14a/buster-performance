#!/bin/bash
# tests.sh NAME: the IR suites by compiler-NAME, from the plain tree (its fixtures), under the lock. Writes tests-NAME.status.
cd ~/buster-fast-bench/3449-claude-epic/tree-p || exit 1
name=$1
L="env EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
: > ../tests-$name.status
for t in test-ir test-ir-simd test-ir-metamorphic test-ir-optimize test-ssa test-ir-lowering test-ir-parse; do
    $L timeout -k 5 300 ../compiler-$name $t > ../tests-$name-$t.log 2>&1
    echo "$t $?" >> ../tests-$name.status
done
echo done >> ../tests-$name.status
