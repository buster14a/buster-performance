#!/bin/bash
set -euo pipefail
bench_dir=$(cd -- "$(dirname -- "$0")" && pwd)
root=$bench_dir/source
cd "$root"
export EXCLUSIVE_OWNER=codex-3439 EXCLUSIVE_TITLE='Qualify precise trigraph detection'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3439
lock=$HOME/buster-fast-bench/exclusive.sh
clang_path=$(find "$HOME/.cache/buster/benchpress-clang" -name clang -type l -print -quit)
export PATH="$(dirname -- "$clang_path"):$PATH"
test "$(git rev-parse HEAD)" = a52f71bc1f09ade27570233b019b3da4b9c7df77
git diff --quiet
"$lock" timeout -k 15 600 env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release --jobs 8 > "$bench_dir/base-build.log" 2>&1
cp build/compiler build/compiler-baseline
GIT_TERMINAL_PROMPT=0 git fetch --depth 2 https://github.com/buster14a/buster.git refs/heads/codex/3439-splice-cleaner
git switch --detach FETCH_HEAD
test "$(git rev-parse HEAD)" = 6740d21cfeeda2d6ad87bb4b50596fba7becbd2d
"$lock" timeout -k 15 600 env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release --jobs 8 > "$bench_dir/head-build.log" 2>&1
cp build/compiler build/compiler-candidate
for side in baseline candidate; do
    status=0
    "$lock" timeout -k 10 180 taskset -c 0-7 "./build/compiler-$side" test-preprocessor --clang "$clang_path" --jobs 8 --part 1/4 > "$bench_dir/test-$side.log" 2>&1 || status=$?
    printf '%s test status %s\n' "$side" "$status"
    if grep -E '^splice scan: .*pass' "$bench_dir/test-$side.log"; then :; else exit 1; fi
done
bash "$bench_dir/corpus-filter.sh"
