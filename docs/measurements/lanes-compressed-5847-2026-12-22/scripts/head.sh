#!/bin/bash
# Builds the head beside main's build, in the same tree, then the gate's inputs: head.sh COMMIT
D=$HOME/buster-fast-bench/5847-claude
cd $D || exit 1
until [ -e results/main.done ]; do sleep 0.5; done
git -C tree fetch -q origin claude/modest-volta-2hkaqh && git -C tree checkout -q $1 || exit 1
scripts/hold.sh build-head-$1 bash -c "cd $D/tree && ./build.sh --config Release" 
cp tree/build/compiler bin/compiler-head || exit 1
{ git -C tree rev-parse HEAD; sha256sum bin/compiler-head; } >> results/builds.txt
T=$(ls -d $HOME/.cache/buster/benchpress-clang/*/bin | head -1)
$T/clang -O2 scripts/sweep.c -o bin/sweep || exit 1
scripts/hold.sh gate-prep scripts/gate-prep.sh
touch results/head-$1.done
