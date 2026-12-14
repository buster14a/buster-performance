#!/bin/bash
# Builds buster's Release compiler in tree $1 under the 9700X lock (one hold).
D=$HOME/buster-fast-bench/4273-opencode
export EXCLUSIVE_OWNER=4273-opencode
export EXCLUSIVE_TITLE="buster#4273 linker kernel time: Release build of $1"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
mkdir -p $D/results
cd $D/$1 || exit 1
rm -f $D/results/build-$1.done
~/buster-fast-bench/exclusive.sh timeout -k 15 1500 ./build.sh --config Release > $D/results/build-$1.log 2>&1
echo "build exit $?" >> $D/results/build-$1.log
git rev-parse HEAD > $D/results/build-$1.commit
echo finished > $D/results/build-$1.done
