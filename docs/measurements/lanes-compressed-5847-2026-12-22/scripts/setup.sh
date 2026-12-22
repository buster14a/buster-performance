#!/bin/bash
# The two trees: `inputs-tree` at #5730's base, whose objects are the `self` input, and `tree` at main, the linker timed.
set -u
D=$HOME/buster-fast-bench/5847-claude
cd $D || exit 1
mkdir -p results bin
git clone -q https://github.com/buster14a/buster tree || exit 1
git -C tree checkout -q ${1:?main commit} || exit 1
git clone -q tree inputs-tree || exit 1
git -C inputs-tree checkout -q 6929515dc457669039e04b570f79136a865a4154 || exit 1
for t in inputs-tree tree; do
    HOLD_SECONDS=540 scripts/hold.sh build-$t bash -c "cd $D/$t && ./build.sh --config Release"
done
cp tree/build/compiler bin/compiler-main || exit 1
{ git -C tree rev-parse HEAD; git -C inputs-tree rev-parse HEAD; sha256sum bin/compiler-main; } > results/builds.txt
scripts/hold.sh prep scripts/prep.sh
echo done > results/setup.done
