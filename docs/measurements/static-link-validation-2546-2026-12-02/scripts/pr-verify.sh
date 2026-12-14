#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=2546-codex
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2546
for i in $(seq 260); do
    if grep -q '^PR_HEAD_BUILD_EXIT=0$' build-pr-head.log && grep -q '^PR_BASE_BUILD_EXIT=0$' build-pr-base.log; then
        break
    fi
    if grep -qE '^PR_(HEAD|BASE)_BUILD_EXIT=[1-9]' build-pr-head.log build-pr-base.log; then
        exit 1
    fi
    sleep 5
done
grep -q '^PR_HEAD_BUILD_EXIT=0$' build-pr-head.log
grep -q '^PR_BASE_BUILD_EXIT=0$' build-pr-base.log
EXCLUSIVE_TITLE='Static link #2546 native A/B' "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 120 bash ./pr-compare.sh
printf 'PR_COMPARE_EXIT=0\n'
EXCLUSIVE_TITLE='Static link #2546 linker correctness' "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 120 bash -c 'tests="$PWD/pr-check.tests"; cd pr-head; if command -v cores >/dev/null; then CORES_TITLE="Static link #2546 linker correctness" CORES_LINK="$EXCLUSIVE_LINK" cores -n 8 -- ./build/compiler parallel --jobs 8 "$tests"; else ./build/compiler parallel --jobs 8 "$tests"; fi'
printf 'PR_TESTS_EXIT=0\n'
