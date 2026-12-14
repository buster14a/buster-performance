#!/usr/bin/env bash
D=~/buster-fast-bench/4245-claude
until grep -q '^done' $D/build.status 2>/dev/null; do sleep 20; done
export EXCLUSIVE_OWNER=4245-claude EXCLUSIVE_TITLE="buster#4245: weakref and alias on the tape path, G2" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4245
rm -f $D/results.tsv
~/buster-fast-bench/exclusive.sh timeout -k 15 900 $D/measure.sh > $D/lock.log 2>&1
echo "measured rc=$?" >> $D/build.status
