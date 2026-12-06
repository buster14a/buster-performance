#!/usr/bin/env bash
set -euo pipefail

case_dir="$(cd "$(dirname -- "$0")" && pwd)"
clang_dir="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378"
export PATH="$HOME/.cache/buster/build-tools/cmake-4.4.3-ninja-1.13.2/bin:$clang_dir/bin:$PATH"
export BUSTER_CLANG_RESOURCE_DIR="$clang_dir/lib/clang/23"
export LD_LIBRARY_PATH="$clang_dir/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export BUSTER_HOST_ARCH=znver5
export BUSTER_TOOLCHAIN=ci
export TMPDIR="$case_dir/tmp"
mkdir -p "$TMPDIR"
cd "$case_dir/tree"
clang --version
cmake --version
ninja --version
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8
./build.sh --config Release --jobs 8
cp -L build/compiler "$case_dir/compiler-head"
sha256sum "$case_dir/compiler-base" "$case_dir/compiler-head"
