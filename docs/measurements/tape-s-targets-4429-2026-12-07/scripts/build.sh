#!/bin/bash
# build.sh SIDE: #4429's Release build of SIDE (base: main at 4f365a0c; head: the branch) under the 9700X's lock, one run.
export EXCLUSIVE_OWNER=claude-4429-ym2wzx EXCLUSIVE_TITLE="-S branch targets by one sort and merge (#4429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4429
B=/home/david/buster-fast-bench/4429-claude
side=$1
cd $B/$side && ~/buster-fast-bench/exclusive.sh timeout -k 10 900 ./build.sh --config Release > $B/results/build-$side.log 2>&1; echo "$side $?" >> $B/results/build-$side.log
