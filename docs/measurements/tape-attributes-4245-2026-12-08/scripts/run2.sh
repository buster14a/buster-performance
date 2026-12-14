#!/usr/bin/env bash
# run2.sh: after slice 1's measurement, #4245 slice 2a's head (b639c3b6) built under the lock and measured against base.
D=~/buster-fast-bench/4245-claude
until grep -q '^measured' $D/build.status 2>/dev/null; do sleep 20; done
export EXCLUSIVE_OWNER=4245-claude EXCLUSIVE_TITLE="buster#4245: musttail on the tape path, G2" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4571
git -C $D/mirror fetch -q origin claude/tape-attributes-4245-2
test -d $D/head2 || git clone -q $D/mirror $D/head2
git -C $D/head2 checkout -q b639c3b6b
(cd $D/head2 && BUSTER_DEBUG_INFO=0 ~/buster-fast-bench/exclusive.sh timeout -k 15 1200 ./build.sh --config Release) > $D/build-head2.log 2>&1
echo "head2 rc=$?" >> $D/build.status
cp $D/head2/build/compiler $D/bin-head2
rm -f $D/results2.tsv
~/buster-fast-bench/exclusive.sh timeout -k 15 900 $D/measure2.sh > $D/lock2.log 2>&1
echo "measured2 rc=$?" >> $D/build.status
