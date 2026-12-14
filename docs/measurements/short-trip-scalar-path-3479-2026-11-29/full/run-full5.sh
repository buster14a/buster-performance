#!/bin/bash
# #3479: the 8 KB harness with the kernels' object at four placements (0, 16, 32, 48 bytes past a 64-byte boundary),
# main, the candidate and clang, both targets, three rounds; each image one locked run.
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3479 EXCLUSIVE_TITLE="GitHub issue #3479: short vectorized calls" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3479
sha256sum -c --quiet images.sha256
mkdir -p results
for round in 1 2 3; do
 for arch in znver5 x86-64; do
  for pad in 0 16 32 48; do
   for side in main cand clang; do
    out=results/$side-$arch-$pad-$round.txt
    "$HOME/buster-fast-bench/exclusive.sh" timeout 120 taskset -c 2 ./harness-$side-$arch-$pad all 0 > $out 2> ${out%.txt}.err
    test "$(wc -l < $out)" -eq 25
   done
  done
 done
 sleep 15
done
echo done > results/DONE
