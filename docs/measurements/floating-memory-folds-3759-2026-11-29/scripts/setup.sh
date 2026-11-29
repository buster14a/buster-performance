#!/bin/bash
# buster#2829 (PR #3759): main and the PR's compilers, built Release under the 9700X lock.
set -u
R=~/buster-fast-bench/2829-claude
cd $R || exit 1
export EXCLUSIVE_OWNER=claude-2829 EXCLUSIVE_TITLE="buster #2829: floating memory operands (PR #3759)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3759
LOCK=~/buster-fast-bench/exclusive.sh
step() { echo "$(date -u +%FT%TZ) $*" >> $R/progress.txt; }
step start
[ -d repo ] || git clone -q https://github.com/buster14a/buster.git repo
git -C repo fetch -q origin main claude/laughing-dirac-cwv1fa
[ -d base ] || git -C repo worktree add -q --detach ../base 3c81242b768e3f2a17ae180aee1c2600aff2b26b
[ -d head ] || git -C repo worktree add -q --detach ../head 7349fd047333e832ee2361f18cdc3fea1dd58cac
git -C base rev-parse HEAD > base.sha; git -C head rev-parse HEAD > head.sha
for t in base head; do
  $LOCK bash -c "cd $R/$t && BUSTER_DEBUG_INFO=0 timeout 1500 ./build.sh --config Release" > $R/build-$t.log 2>&1
  step "built $t: $?"
done
mkdir -p inputs/lua-src inputs/scripts inputs/ref
cp ~/buster-fast-bench/2924-c-df-claude/c3pr/inputs/lua-5.4.8/src/*.[ch] inputs/lua-src/
cp ~/buster-fast-bench/3309-claude/inputs/speedtest1.c inputs/
cp ~/buster-fast-bench/3479-codex-5Wh69P0d/2829-programs/scripts/*.lua inputs/scripts/
cp ~/buster-fast-bench/3479-codex-5Wh69P0d/2829-programs/ref/* inputs/ref/
step "inputs copied"
