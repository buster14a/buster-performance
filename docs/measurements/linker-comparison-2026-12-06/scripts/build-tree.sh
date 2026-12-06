#!/bin/bash
# Builds buster's Release compiler at the shipped tree, under the 9700X lock (one hold).
D=$HOME/buster-fast-bench/linkers-claude
export EXCLUSIVE_OWNER=linkers-claude
export EXCLUSIVE_TITLE="Linker comparison: buster vs mold, wild, lld, GNU ld, gold, bald, radlink"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01EgbxneMqqh8SLxi9beRj51
echo $$ > $D/results/build.pid
cd $D/tree
~/buster-fast-bench/exclusive.sh timeout -k 15 1200 ./build.sh --config Release > $D/results/build.log 2>&1
echo "build exit $?" >> $D/results/build.log
echo finished > $D/results/build.done
