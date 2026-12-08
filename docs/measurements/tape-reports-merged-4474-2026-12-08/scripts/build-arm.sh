#!/bin/bash
# #4474 takeover: a Release build for znver5 of one arm (base: main; head: the merged PR), one lock hold.
# usage: build-arm.sh NAME REV
set -euo pipefail
D=~/buster-fast-bench/4403-claude
export EXCLUSIVE_OWNER=claude-4474 EXCLUSIVE_TITLE="PR #4474 takeover: tape reports, merged tree" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4474
export BUSTER_HOST_ARCH=znver5
name=$1; rev=$2
tree=$D/$name
cd $D/buster
if [ ! -d $tree ]; then git worktree add -q --detach $tree $rev; else git -C $tree checkout -q --detach $rev; fi
cd $tree
timeout -k 5 3000 ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > $D/$name.build.log 2>&1 || { echo "BUILD FAILED $name"; tail -20 $D/$name.build.log; exit 1; }
tail -1 $D/$name.build.log; git log --oneline -1; ls -la build/compiler; sha256sum build/compiler
echo "BUILD-DONE $name"
