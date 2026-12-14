#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# What each redesign merge changed in the coverage contract, against its own
# first parent, so that changes other pull requests made the same week stay
# out of it:
#
#   audit-diffs.sh BUSTER_CHECKOUT > coverage/diffs.txt
#
# The checkout needs history back to 2026-12-08 (git fetch --shallow-since).
set -euo pipefail
checkout=${1:?BUSTER_CHECKOUT}
git() { command git -C "$checkout" "$@"; }
merges='1c4f2307:#4541 Phase 1
80e4fa4d:#4546 Phase 2
8eead783:#5078 Phase 3
72c4848f:#5090 Phase 4
66346560:#5112 Phase 5'
inventory() { git show "$1:tools/ci/correctness.tests" | grep -v '^[[:space:]]*#' | sed -E 's/ \[[0-9]+ CPUs?\]$//'; }
while IFS=: read -r merge name; do
    printf '== %s (%s)\n' "$name" "$(git rev-parse "$merge")"
    printf -- '-- files changed\n'
    git diff --stat=160 "$merge^1" "$merge" | sed 's/^/   /'
    printf -- '-- tools/ci/correctness.tests: headings before and after, and every change other than comments and CPU budgets\n'
    printf '   %s -> %s headings\n' "$(git show "$merge^1:tools/ci/correctness.tests" | grep -c '^== ')" "$(git show "$merge:tools/ci/correctness.tests" | grep -c '^== ')"
    if diff <(inventory "$merge^1") <(inventory "$merge") > /dev/null; then
        printf '   no change but comments and "[N CPUs]" budgets\n'
    else
        diff <(inventory "$merge^1") <(inventory "$merge") | sed 's/^/   /' || true
    fi
    printf -- '-- steps that gained continue-on-error\n'
    git diff -U40 "$merge^1" "$merge" -- .github | awk '/^[ +-] *- name:/ { step = $0 } /^\+.*continue-on-error/ { sub(/^[ +-] *- name: */, "", step); print "   " step }'
    printf -- '-- workflow steps removed (names on - lines without a matching + line)\n'
    diff <(git diff "$merge^1" "$merge" -- .github | sed -n 's/^-[[:space:]]*- name: //p' | sort -u) \
         <(git diff "$merge^1" "$merge" -- .github | sed -n 's/^+[[:space:]]*- name: //p' | sort -u) | sed -n 's/^< /   /p' || true
done <<< "$merges"
printf '== Phase 3: the fuzz campaigns\n'
for revision in 8eead783^1 8eead783; do
    printf -- '-- %s\n' "$revision"
    git show "$revision:.github/workflows/drawn.yml" | grep -E -- '--fuzz -seed=|runs=10000|runs=100000|entries=|BUSTER_FUZZ_ENTRY: |cmp |deadly signal' | grep -v '^[[:space:]]*#' | sed 's/^[[:space:]]*/   /' || true
done
printf '== Phase 5: build_regression.c steps, full run before and shard table after\n'
git show 66346560^1:tools/ci/build_regression.c | awk '/^int main/ { f = 1 } f' | grep -oE '(check|capture)_[a-z_]+\(' | sed 's/^/   before: /'
git show 66346560:tools/ci/build_regression.c | sed -n '/^static const RegressionStep regression_steps\[\] = {/,/^};/p' | sed 's/^/   after: /'
printf '== Phase 5: self-host smoke commands, sorted, before and after\n'
for revision in 66346560^1 66346560; do
    printf '   %s: %s\n' "$revision" "$(git show "$revision:tools/ci/selfhost.c" | awk '/selfhost_smoke\[\] *=/ { f = 1 } f { print } f && /};/ { exit }' | grep -o '"[a-z0-9-]*"' | sort | tr '\n' ' ')"
done
printf '== Phase 4: units the hosted rows leave out (BUSTER_OMIT_BENCHMARKS=1), and who still builds them\n'
git grep -n 'BUSTER_OMIT_BENCHMARKS' 72c4848f -- .github tools/ci/selfhost.c | sed 's/^/   /'
