#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")/compiler"
source ../../settings.sh
compiler=$PWD/../compilers/tuned
out=$PWD/../verify
tool_paths=$(bash tools/ci/session-toolchain.sh stage)
clang_dir=${tool_paths##*:}
BUSTER_CI_CACHE=$HOME/.cache/buster/ci BUSTER_CI_OFFLINE=1 bash tools/ci/fetch-c-testsuite.sh "$out/c-testsuite"
status=0
"$compiler" test-c-testsuite --tier1 --check-code-size --subset tests/c-testsuite/subset.txt --clang "$clang_dir/clang" "$out/c-testsuite" > "$out/test-c-testsuite.log" 2>&1 || status=$?
printf 'test-c-testsuite\t%s\n' "$status"
status=0
"$compiler" measure-tier1-programs --sizes-only --check-code-size --clang "$clang_dir/clang" --sqlite "$INPUTS/sqlite" --lua "$INPUTS/lua/lua-5.4.8/src" > "$out/corpus-sizes.log" 2>&1 || status=$?
printf 'corpus sizes\t%s\n' "$status"
