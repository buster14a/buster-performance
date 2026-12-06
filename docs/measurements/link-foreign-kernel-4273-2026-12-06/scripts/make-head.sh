#!/bin/bash
# make-head.sh LABEL PATCH: a copy of base (reflinked, with its build tree) with PATCH applied, then built under the lock.
D=$HOME/buster-fast-bench/4273-opencode
cd $D
while [ ! -e results/build-base.done ]; do sleep 5; done
rm -rf $1
cp -a --reflink=auto base $1
cd $1 && git apply --whitespace=nowarn ../patches/$2 && git diff --stat > ../results/make-$1.diffstat
cd $D && scripts/build-tree.sh $1
mkdir -p bin
cp base/build/compiler bin/compiler-base
cp $1/build/compiler bin/compiler-$1
sha256sum bin/compiler-* > results/make-$1.sha256
echo finished > results/make-$1.done
