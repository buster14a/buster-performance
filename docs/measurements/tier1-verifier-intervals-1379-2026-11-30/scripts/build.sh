#!/bin/bash
# Issue 1379 (session p8stzc): build a tree's Release znver5 compiler under the lock.
# Usage: build.sh TREE  (takes the lock itself)
set -uo pipefail
cd "$(dirname "$0")"
tree=$1
export EXCLUSIVE_OWNER=claude-1379-p8 EXCLUSIVE_TITLE="Issue 1379: verifier share (build $tree)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1379
( cd $tree && "$HOME/buster-fast-bench/exclusive.sh" env BUSTER_HOST_ARCH=znver5 ./build.sh --config Release ) > build-$tree.log 2>&1
echo "exit $?" >> build-$tree.log
cp $tree/build/compiler compiler-$tree 2>/dev/null
touch build-$tree.done
