#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#4388: ROUNDS rounds of measure.sh, each its own hold of the 9700X, a pause between them for other waiters.
#   rounds.sh FIRST LAST OUT (absolute)
set -uo pipefail
dir=$HOME/buster-fast-bench/4388-claude
first=$1
last=$2
out=$3
mkdir -p "$out"
for ((r = first; r <= last; r += 1)); do
    EXCLUSIVE_OWNER=claude-4388 EXCLUSIVE_TITLE="exit helper collapse noise: A/B round $r" \
    EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4388 \
        ~/buster-fast-bench/exclusive.sh timeout -k 5 420 "$dir/scripts/measure.sh" "$r" "$out/round-$r" >> "$out/rounds.log" 2>&1
    echo "round $r exit $? $(date -u +%FT%TZ)" >> "$out/rounds.log"
    sleep 20
done
echo done > "$out/done"
