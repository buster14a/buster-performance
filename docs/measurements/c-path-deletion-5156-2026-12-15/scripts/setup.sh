#!/bin/bash
# #5156: Release builds of main's base (8943d389) and the branch head (265ce489), each under the lock.
set -u
D=~/buster-fast-bench/5156-claude
mkdir -p $D/out
cd $D
export EXCLUSIVE_OWNER=claude-5156 EXCLUSIVE_TITLE="Delete the C compile path from main (#5156)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5156
X=~/buster-fast-bench/exclusive.sh
BASE=8943d389662ccffbc61e7ff01b5182a67ba7f216
HEAD=265ce48984dfcf3069ada80db6d73679e9581603
if [ ! -d head ]; then
  git clone -q --no-checkout https://github.com/buster14a/buster.git head || exit 1
  git -C head fetch -q origin claude/sleepy-curie-s72bp4 $BASE || exit 1
  git -C head checkout -q $HEAD || exit 1
  git -C head worktree add -q --detach $D/base $BASE || exit 1
fi
git -C head rev-parse HEAD > out/head.rev
git -C base rev-parse HEAD > out/base.rev
for arm in base head; do
  $X bash -c "cd $D/$arm && ./build.sh --config Release" > out/build-$arm.log 2>&1
  echo "build $arm exit $?" >> out/status.txt
  sha256sum $D/$arm/build/compiler >> out/compilers.sha256
  ls -l $D/$arm/build/compiler >> out/compilers.size
done
echo setup-done >> out/status.txt
