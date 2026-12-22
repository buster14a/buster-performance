#!/bin/bash
D=$HOME/buster-fast-bench/5861-claude/exact; cd $D; export P="0 16 32 48 64 80 96 112"
for c in sqlite lua ctest musl; do
 EXCLUSIVE_OWNER=claude-5861 EXCLUSIVE_TITLE="Wavefront: aligned on functions (#5861)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5888 ~/buster-fast-bench/exclusive.sh timeout -k 5 110 ./ab.sh $c > $D/$c.log 2>&1; echo "exit $?" >> $D/$c.log
done; echo done > $D/done
