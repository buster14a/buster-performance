#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname -- "$0")" && pwd)"
cd "$root"
export PATH="$HOME/.cache/buster/build-tools/cmake-4.4.3-ninja-1.13.2/bin:$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH"
export EXCLUSIVE_OWNER=Codex-3454
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454#issuecomment-7447039770
lock="$HOME/buster-fast-bench/exclusive.sh"

test -x ./compiler-base
git -C tree apply --check "$root/production-v4.patch"
git -C tree apply "$root/production-v4.patch"
EXCLUSIVE_TITLE='Build Release candidate for unwind validation' "$lock" timeout -k 10 300 bash build-release.sh head > build-head.log 2>&1
EXCLUSIVE_TITLE='Run the unwind scanner and executable tests' "$lock" timeout -k 5 75 ./compiler-head test-executable > test-executable.log 2>&1
mkdir -p fixtures
EXCLUSIVE_TITLE='Check C and C++ link outputs against LLD' "$lock" timeout -k 5 75 ./compiler-head test-foreign-corpus --compilers gcc --linkers ld.lld --directory "$root/fixtures" --keep > test-corpus.log 2>&1
for mode in dynamic static; do
    for lanes in 1 8; do
        EXCLUSIVE_TITLE="Compare complete $mode links with $lanes lanes" "$lock" timeout -k 5 75 bash measure-links.sh "$mode" "$lanes" > "link-$mode-$lanes.log" 2>&1
    done
done
