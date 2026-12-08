#!/usr/bin/env bash
# build.sh: Release builds of base and head, each under the lock (one hold per build).
D=~/buster-fast-bench/4249-claude
export EXCLUSIVE_OWNER=4249-claude EXCLUSIVE_TITLE="buster#4249: typeof and __auto_type on the tape path, G2" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4249
for t in base head; do
  (cd $D/$t && BUSTER_DEBUG_INFO=0 ~/buster-fast-bench/exclusive.sh timeout -k 15 1200 ./build.sh --config Release) > $D/build-$t.log 2>&1
  echo "$t rc=$?" >> $D/build.status
  cp $D/$t/build/compiler $D/bin-$t
done
echo done >> $D/build.status
