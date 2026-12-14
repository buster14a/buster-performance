#!/bin/bash
# setup.sh BUNDLE REF: a clone of the second pass's tree with BUNDLE's REF fetched (REF is HEAD_COMMIT's tree as a
# commit of its own, its parent BASE's); BASE's Release build and then HEAD_COMMIT's, in the same tree (a lock hold
# each); the small inputs and the runner are the second pass's. The tree stays at HEAD_COMMIT's for harness-job.sh.
set -euo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $W/results $W/inputs $W/lists $T
cd $W
if [ ! -d $W/tree ]; then git clone -q $P/tree $W/tree; fi
git -C $W/tree fetch -q "$1" "$2"
head=$(git -C $W/tree rev-parse FETCH_HEAD)
for k in base head; do
    if [ $k = base ]; then c=$head^; commit=$BASE; tree=$BASE_TREE; else c=$head; commit=$HEAD_COMMIT; tree=$HEAD_TREE; fi
    git -C $W/tree checkout -q --detach $c
    [ "$(git -C $W/tree rev-parse HEAD^{tree})" = $tree ] || { echo "$k: not $commit's tree"; exit 1; }
    echo $commit > results/$k.commit
    echo $tree > results/$k.tree
    (cd $W/tree && $LOCK timeout -k 15 900 ./build.sh --config Release) > results/build.$k.log 2>&1
    cp $W/tree/build/compiler $W/compiler-$k
done
rm -rf $W/tree/build
cp $P/inputs/* $W/inputs/
cp $P/runlist $W/runlist
echo setup-done
