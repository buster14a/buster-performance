#!/bin/bash
# #5003: Release builds of main (8fba664d) and the branch (4bd85ba9), each under the lock.
set -u
D=~/buster-fast-bench/5003-claude
mkdir -p $D/out
cd $D
export EXCLUSIVE_OWNER=claude-5003 EXCLUSIVE_TITLE="GitHub issue #5003" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5003
X=~/buster-fast-bench/exclusive.sh
if [ ! -d head ]; then
  git clone -q --no-checkout https://github.com/buster14a/buster.git head || exit 1
  git -C head fetch -q origin claude/zen-newton-ikzvot 8fba664da4d4e4938f92b3ed7f0eecb91188b907 || exit 1
  git -C head checkout -q 4bd85ba965c046663685c6cc56c4b36a355d97a6 || exit 1
  git -C head worktree add -q --detach $D/base 8fba664da4d4e4938f92b3ed7f0eecb91188b907 || exit 1
fi
git -C head rev-parse HEAD > out/head.rev
git -C base rev-parse HEAD > out/base.rev
for arm in base head; do
  $X bash -c "cd $D/$arm && ./build.sh --config Release" > out/build-$arm.log 2>&1
  echo "build $arm exit $?" >> out/status.txt
  sha256sum $D/$arm/build/compiler >> out/compilers.sha256
done
echo setup-done >> out/status.txt
