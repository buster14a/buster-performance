#!/bin/bash
# Build both trees, each under the lock for its own run.
D=~/buster-fast-bench/4371-claude
export EXCLUSIVE_OWNER=claude-4371 EXCLUSIVE_TITLE="#4371 identifier table growth in place: 9700X before/after" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4371
for t in before after; do
  cd $D/$t && ~/buster-fast-bench/exclusive.sh timeout -k 10 1800 ./build.sh --config Release > $D/build-$t.log 2>&1
  echo "$t exit $?" >> $D/build.status
  cp $D/$t/build/compiler $D/compiler-$t
done
echo done >> $D/build.status
