#!/bin/bash
# One hold an arm: buster's Release build with the 9700X job's toolchain, in the census's cloned tree.
#   build-arms.sh base COMMIT           checks COMMIT out and builds it
#   build-arms.sh head PATCH            applies PATCH to the tree as base left it and builds
# The executable goes to steps/bin/compiler-ARM, its hash to results/build-ARM.txt.
set -u
D=$HOME/buster-fast-bench/inflate-census-claude
S=$D/steps
arm=$1
cd $D/tree || exit 1
if [ $arm = base ]; then
    git fetch -q origin main && git checkout -q --detach $2 || exit 1
else
    git apply --check $2 && git apply $2 || exit 1
fi
git rev-parse HEAD
git status --short
time ./build.sh --config Release
status=$?
echo "build exit $status"
[ $status = 0 ] || exit 1
mkdir -p $S/bin
cp build/compiler $S/bin/compiler-$arm
{ git rev-parse HEAD; git diff --stat; sha256sum $S/bin/compiler-$arm; } > $S/results/build-$arm.txt
cat $S/results/build-$arm.txt
