#!/usr/bin/env bash
# buildld.sh ARM: Release's buster-ld by the tree's own build.sh, BUSTER_HOST_ARCH=znver5 (base: -march=znver5).
set -euo pipefail
. "$HOME/buster-fast-bench/5827-claude/scripts/corp.sh"
cd "$ROOT/$1"; BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags | tr '\0' ' '; echo
BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release --target buster-ld 2>&1 | tail -3
cp -L build/buster-ld "$ROOT/bin-$1/buster-ld"; sha256sum "$ROOT/bin-$1/buster-ld"
