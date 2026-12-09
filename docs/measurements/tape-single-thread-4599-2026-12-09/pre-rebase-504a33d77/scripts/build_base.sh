#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/antigravity-perf"
cd "$DIR/tree"
export EXCLUSIVE_OWNER=antigravity-perf
export EXCLUSIVE_TITLE="single-thread several GB/s baseline build (504a33d77)"
export EXCLUSIVE_LINK="antigravity-session-44b03e8f"
export BUSTER_HOST_ARCH=znver5
"$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 300 ./build.sh --config Release
cp -f build/compiler "$DIR/bin/compiler-base"
echo "BUILD_DONE $(sha256sum "$DIR/bin/compiler-base")"
