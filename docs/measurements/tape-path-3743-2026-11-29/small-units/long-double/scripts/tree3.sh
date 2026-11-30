#!/bin/bash
# tree3.sh REVISION: tree-main at the pull request branch's REVISION (or main's), built Release for znver5 with the
# job's toolchain. Run under the lock.
set -euo pipefail
cd ~/buster-fast-bench/3743-claude/tree-main
git checkout -q -- . && git clean -fdq src
git fetch -q origin main claude/great-ride-jybvh7
git checkout -q --detach "$1"
git log --oneline -1; git status --short | head -12
BUSTER_HOST_ARCH=znver5 ./build.sh --config Release 2>&1 | tail -2
