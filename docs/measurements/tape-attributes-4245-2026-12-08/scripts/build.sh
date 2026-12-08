#!/usr/bin/env bash
# build.sh: Release builds of base (main 24439e29) and #4245 slice 1's head, each under the lock (one hold per build).
D=~/buster-fast-bench/4245-claude
export EXCLUSIVE_OWNER=4245-claude EXCLUSIVE_TITLE="buster#4245: weakref and alias on the tape path, G2" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4245
for t in base head; do
  (cd $D/$t && BUSTER_DEBUG_INFO=0 ~/buster-fast-bench/exclusive.sh timeout -k 15 1200 ./build.sh --config Release) > $D/build-$t.log 2>&1
  echo "$t rc=$?" >> $D/build.status
  cp $D/$t/build/compiler $D/bin-$t
done
echo done >> $D/build.status
