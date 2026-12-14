#!/bin/sh
# Builds one tree (before or after) Release under the 9700X lock.
D=$HOME/buster-fast-bench/4414-claude
cd $D/$1 && EXCLUSIVE_OWNER=claude-4414 EXCLUSIVE_TITLE="#4414 branch fold chain memo: 9700X before/after" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4414 \
  ~/buster-fast-bench/exclusive.sh timeout -k 10 1800 ./build.sh --config Release > $D/build-$1.log 2>&1
echo "EXIT $?" >> $D/build-$1.log
