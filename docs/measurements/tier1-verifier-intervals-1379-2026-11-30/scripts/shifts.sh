#!/bin/bash
# Issue 1379 (session p8stzc): build a tree's four placements of main_unit_backend.c's code under the lock.
# Usage: shifts.sh TREE  (takes the lock itself)
set -uo pipefail
cd "$(dirname "$0")"
tree=$1
export EXCLUSIVE_OWNER=claude-1379-p8 EXCLUSIVE_TITLE="Issue 1379: verifier share (placements of $tree)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1379
rm -rf shifts-$tree
( cd $tree && "$HOME/buster-fast-bench/exclusive.sh" env BUSTER_HOST_ARCH=znver5 ./build.sh shifts ../shifts-$tree main_unit_backend.c 0 1088 2176 3264 ) > shifts-$tree.log 2>&1
echo "exit $?" >> shifts-$tree.log
touch shifts-$tree.done
