#!/bin/bash
# #3479: the 8 KB harness, each build three times, interleaved, one locked run each.
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3479 EXCLUSIVE_TITLE="GitHub issue #3479: short vectorized calls" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3479
sha256sum -c --quiet images.sha256
mkdir -p results
for round in 1 2 3; do
 for arch in znver5 x86-64; do
  for side in scalar base candA clang; do
   "$HOME/buster-fast-bench/exclusive.sh" timeout 170 taskset -c 2 ./harness-$side-$arch all 0 > results/$side-$arch-$round.txt 2> results/$side-$arch-$round.err
   test "$(wc -l < results/$side-$arch-$round.txt)" -eq 25
  done
 done
 sleep 20
done
echo done > results/DONE
