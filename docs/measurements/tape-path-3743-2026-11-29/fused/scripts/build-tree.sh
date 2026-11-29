#!/bin/bash
# build-tree.sh REVISION: tree-main at the PR branch's REVISION, Release for znver5 with the job's toolchain
set -euo pipefail
cd ~/buster-fast-bench/3743-claude/tree-main
git fetch -q origin claude/great-ride-jybvh7
git checkout -q --detach "$1"
git log --oneline -1
BUSTER_HOST_ARCH=znver5 ./build.sh --config Release 2>&1 | tail -3
