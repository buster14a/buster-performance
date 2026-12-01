#!/usr/bin/env bash
# Build one worktree on benchpress under the lock. Usage: bp-build.sh TREE
set -euo pipefail
tree=$1
cd ~/buster-fast-bench/3743-claude-rad/$tree
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release > ../build-$tree.log 2>&1
echo "exit $?" >> ../build-$tree.log
