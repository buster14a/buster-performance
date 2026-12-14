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
test "$(git rev-parse HEAD)" = 6740d21cfeeda2d6ad87bb4b50596fba7becbd2d
for side in baseline candidate; do
    status=0
    "$lock" timeout -k 10 180 taskset -c 0-7 "./build/compiler-$side" test-preprocessor --clang --jobs 8 > "$bench_dir/test-$side.log" 2>&1 || status=$?
    printf '%s test status %s\n' "$side" "$status"
    if grep -E '^splice scan: .*pass' "$bench_dir/test-$side.log"; then :; else exit 1; fi
done
bash "$bench_dir/corpus-filter.sh"
