#!/bin/bash
# m1.sh: homes1 (main 4ac7e36c + homes1.patch) built, its programs' objects and outputs, then 11 rounds of each
# program against direct and tape (one lock hold a program).
set -uo pipefail
S=/tmp/3820-claude-g1/homes/scripts
W=/tmp/3820-claude-g1/homes
grep -q '^homes1	' $W/configs.tsv || printf 'homes1\thomes1\t-\n' >> $W/configs.tsv
$S/tree.sh homes1 4ac7e36c01fe3b3a02ea77ece437644f899e83c1 $W/patches/homes1.patch || exit 1
$S/objects.sh homes1
echo "== quality"; cat $W/results/quality/check.homes1.log; grep -c FAILED $W/results/quality/build.homes1.log
for p in calls arithmetic musl closures strings tables speedtest1; do
    $S/run.sh $p 11 direct tape homes1
done
$S/summarize.sh direct,tape,homes1 calls arithmetic musl closures strings tables speedtest1
echo done
