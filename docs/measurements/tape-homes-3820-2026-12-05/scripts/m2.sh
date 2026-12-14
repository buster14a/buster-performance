#!/bin/bash
# m2.sh: homes2 (main 4ac7e36c + homes2.patch: homes1 with G2's trims, the same code) built; its objects and outputs,
# compared with homes1's byte for byte; then G1's compile of sqlite3.c, Lua's units, an empty unit 500 times (11 rounds)
# and musl's units (5) by direct (c84011a1), tape (main) and homes2.
set -uo pipefail
S=/tmp/3820-claude-g1/homes/scripts
W=/tmp/3820-claude-g1/homes
grep -q '^homes2	' $W/configs.tsv || printf 'homes2\thomes2\t-\n' >> $W/configs.tsv
$S/tree.sh homes2 4ac7e36c01fe3b3a02ea77ece437644f899e83c1 $W/patches/homes2.patch || exit 1
$S/objects.sh homes2
echo "== homes1 against homes2's objects"
(cd $W/objects/homes1 && find . -name '*.o' | sort) > $W/results/quality/homes2.objects
differ=0
while read -r f; do cmp -s $W/objects/homes1/$f $W/objects/homes2/$f || { echo "differs: $f"; differ=$((differ + 1)); }; done < $W/results/quality/homes2.objects
echo "objects $(wc -l < $W/results/quality/homes2.objects), differing $differ"
for corpus in sqlite lua empty; do $S/compile.sh $corpus 11 direct tape homes2; done
$S/compile.sh musl 5 direct tape homes2
echo done
