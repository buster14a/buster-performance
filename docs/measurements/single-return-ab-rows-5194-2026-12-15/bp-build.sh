#!/bin/bash
# Build main, #5188 and the #5194 fix, plus main's placement shifts, one lock hold per build.
set -u
D=~/buster-fast-bench/5194-claude
export EXCLUSIVE_OWNER=claude-5194 EXCLUSIVE_TITLE="5194: single-return A/B slowdowns" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5194
cd $D || exit 1
[ -d repo ] || git clone -q https://github.com/buster14a/buster.git repo || exit 1
cd repo && git fetch -q origin main claude/brave-galileo-n9yyhb || exit 1
cd $D
for t in main pr fix; do
  [ -d $t ] || git -C repo worktree add -q --detach $D/$t ee024c81 || exit 1
done
git -C pr checkout -q --detach dde44d0f || exit 1
git -C fix checkout -q --detach dde44d0f && git -C fix -c user.name=x -c user.email=x@x am -q < $D/fix.patch || exit 1
for t in main pr fix; do
  (cd $t && ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release > $D/build-$t.log 2>&1) || { echo "build $t failed"; exit 1; }
  cp $t/build/cmake/znver5-g0/Release/compiler $D/compiler-$t || exit 1
done
for src in main.c main_unit_executable.c x86_64_disassembler_benchmark.c; do
  for t in main pr; do
    (cd $t && ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh shifts $D/shifts-$t-${src%.c} $src 16 32 48 64 > $D/shifts-$t-${src%.c}.log 2>&1) || echo "shifts $t $src failed"
  done
done
echo done
