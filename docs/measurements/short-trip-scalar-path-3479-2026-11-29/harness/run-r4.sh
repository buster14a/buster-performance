#!/bin/bash
# #3479: round 3's objects relinked in another order (cand, main, scalar), residues 0 and 16 at znver5, to tell a
# residue's effect from one image's layout.
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3479 EXCLUSIVE_TITLE="GitHub issue #3479: short vectorized calls" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3479
sha256sum -c --quiet images.sha256
mkdir -p results
for pad in 0 16; do
 "$HOME/buster-fast-bench/exclusive.sh" timeout 170 taskset -c 2 ./t-znver5/bench-$pad $pad 6 > results/znver5-$pad.txt.tmp 2> results/znver5-$pad.err
 mv results/znver5-$pad.txt.tmp results/znver5-$pad.txt
done
echo done > results/DONE
