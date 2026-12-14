#!/bin/bash
set -euo pipefail
campaign=$(cd "$(dirname "$0")" && pwd)
cd "$campaign/tree"
clang_dir="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378"
export PATH="$clang_dir/bin:$HOME/.cache/buster/build-tools/cmake-4.4.3-ninja-1.13.2/bin:$PATH"
export LD_LIBRARY_PATH="$clang_dir/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export BUSTER_CLANG_RESOURCE_DIR="$clang_dir/lib/clang/23"
export BUSTER_HOST_ARCH=znver5
host_state() {
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -15 || true
    cat /proc/loadavg
}
host_state
git rev-parse HEAD
clang --version
sha256sum "$campaign/comdat-v9.patch"
./build.sh --config Release --jobs 8
cp -pL build/compiler "$campaign/compiler-head"
sha256sum "$campaign/compiler-head" > "$campaign/head.sha256"
host_state
