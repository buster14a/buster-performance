#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Regenerate the tables in a scratch directory and compare the tracked copies.
set -euo pipefail
record=$(cd "$(dirname "$0")" && pwd)
lab=$record/../wavefront-4961-strict-10x-2026-12-26/lab
work=$(mktemp -d)
trap 'find "$work" -depth -delete' EXIT
cd "$work"
ln -s "$record/raw" raw
for name in report account; do
    clang -std=gnu11 -O2 -Wall -Wextra -Werror -Wno-unused-function -I"$lab" "$record/$name.c" -lm -o "$name"
    "./$name"
done
for file in timing.tsv pads.tsv memory.tsv counters.tsv musl.tsv; do
    cmp "$file" "$record/$file"
done
cd "$record"
for name in layout independent-layout; do
    test "$(grep -c 'PASS (base and head have equal addr & 0xfff for 7/7 symbols at each of 4 pads)' "data/$name-0.log")" = 3
done
for suite in diag sema calls values preamble driver; do
    for arm in od of cd cf; do
        grep -Fxq "$suite"$'\t'"$arm"$'\t0' validation.tsv
        test -s "validation/$suite-$arm.log"
    done
done
test "$(wc -l <validation.tsv)" = 24
test "$(grep -c 'PASS, 8192 sets' tests/members.log)" = 4
test "$(wc -l <tests/io.tsv)" = 181
grep -q '^PASS objects' tests/include.log
if [[ -f SHA256SUMS ]]; then sha256sum --quiet -c SHA256SUMS; fi
echo 'PASS timing, sample order, object digests, memory, PMU, placements and check receipts'
