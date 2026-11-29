#!/bin/bash
# tree.sh REVISION: a clone of the repository at the PR branch's REVISION in tree-main (made if it isn't there),
# built Release for znver5 with the job's toolchain. Run under the lock.
set -euo pipefail
cd ~/buster-fast-bench/3743-claude
[ -d tree-main ] || git clone -q https://github.com/buster14a/buster.git tree-main
cd tree-main
git fetch -q origin claude/great-ride-jybvh7
git checkout -q --detach "$1"
git log --oneline -1
BUSTER_HOST_ARCH=znver5 ./build.sh --config Release 2>&1 | tail -3
