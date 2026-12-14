#!/bin/bash
# tree2.sh REVISION [PATCH]: tree-main at main's REVISION, with PATCH applied to its sources where one is given, built
# Release for znver5 with the job's toolchain. Run under the lock.
set -euo pipefail
cd ~/buster-fast-bench/3743-claude/tree-main
git checkout -q -- . && git clean -fdq src
git fetch -q origin main
git checkout -q --detach "$1"
[ -n "${2:-}" ] && git apply "$2"
git log --oneline -1; git status --short | head -12
BUSTER_HOST_ARCH=znver5 ./build.sh --config Release 2>&1 | tail -2
