#!/usr/bin/env bash
# Build one worktree of my directory on benchpress under the lock. Usage: bp-build.sh TREE [COMMIT]
set -uo pipefail
cd ~/buster-fast-bench/tape-claude-ky3spc
tree=$1; commit=${2:-}
if [ ! -d "$tree" ]; then git -C repo worktree add --detach "../$tree" "${commit:-origin/main}" > /dev/null 2>&1; fi
cd "$tree"
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 ./build.sh --config Release > ../build-$tree.log 2>&1
echo "exit $?" >> ../build-$tree.log
