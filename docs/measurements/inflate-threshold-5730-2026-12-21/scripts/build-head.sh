#!/bin/bash
set -u
D=$HOME/buster-fast-bench/5730-opencode
cd $D || exit 1
mkdir -p bin results
if [ ! -f bin/compiler-base ]; then cp tree/build/compiler bin/compiler-base || exit 1; fi
git -C tree rev-parse HEAD > results/base-commit.txt
sha256sum bin/compiler-base > results/build-base.txt
cat results/base-commit.txt results/build-base.txt
git -C tree fetch -q origin opencode-deepseek-max/5730-inflate-short-stream-threshold || exit 1
git -C tree checkout -q bdd7b76260003b15a9322a5c23a1a54b9034ed82 || exit 1
cd tree || exit 1
time ./build.sh --config Release
status=$?
echo "build exit $status"
cp build/compiler $D/bin/compiler-head || exit 1
git rev-parse HEAD
git status --short
sha256sum $D/bin/compiler-head
{ git rev-parse HEAD; git diff --stat; sha256sum $D/bin/compiler-head; } > $D/results/build-head.txt
cat $D/results/build-head.txt
exit $status
