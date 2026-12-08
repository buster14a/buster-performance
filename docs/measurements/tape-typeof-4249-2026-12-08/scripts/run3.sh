#!/usr/bin/env bash
# run2.sh: head rebuilt at b3d4e06e, then G2 at 3563a164 (measure.sh), each in its own hold.
D=~/buster-fast-bench/4249-claude
export EXCLUSIVE_OWNER=4249-claude EXCLUSIVE_TITLE="buster#4249: typeof and __auto_type on the tape path, G2 at 3563a164" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4565
(cd $D/head && BUSTER_DEBUG_INFO=0 ~/buster-fast-bench/exclusive.sh timeout -k 15 1200 ./build.sh --config Release) > $D/build-head3.log 2>&1
echo "head3 rc=$?" >> $D/build.status
cp $D/head/build/compiler $D/bin-head
git -C $D/head log -1 --oneline >> $D/revisions.txt
~/buster-fast-bench/exclusive.sh timeout -k 15 900 $D/measure.sh > $D/lock3.log 2>&1
echo "measured3 rc=$?" >> $D/build.status
