#!/bin/bash
# setup.sh BUNDLE REF: a clone of the first pass's tree with BUNDLE's REF fetched (HEAD_COMMIT's tree as a commit of its
# own, its parent the first pass's head's) and HEAD_COMMIT's Release build (a lock hold); the base's build is the first
# pass's, as are the small inputs and the runner.
set -euo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $W/results $W/inputs $W/lists $T
cd $W
if [ ! -d $W/tree ]; then git clone -q $P/tree $W/tree; fi
git -C $W/tree fetch -q "$1" "$2"
git -C $W/tree checkout -q --detach FETCH_HEAD
[ "$(git -C $W/tree rev-parse HEAD^{tree})" = $HEAD_TREE ] || { echo "head: not $HEAD_COMMIT's tree"; exit 1; }
[ "$(cat $P/results/base.tree)" = $BASE_TREE ] || { echo "base: not $BASE's tree"; exit 1; }
echo $HEAD_COMMIT > results/head.commit
echo $HEAD_TREE > results/head.tree
echo $BASE > results/base.commit
echo $BASE_TREE > results/base.tree
(cd $W/tree && $LOCK timeout -k 15 900 ./build.sh --config Release) > results/build.head.log 2>&1
cp $W/tree/build/compiler $W/compiler-head
rm -rf $W/tree/build
cp $P/compiler-base $W/compiler-base
cp $P/results/build.base.log results/build.base.log
cp $P/inputs/* $W/inputs/
cp $P/runlist $W/runlist
echo setup-done
