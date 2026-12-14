#!/bin/bash
# #3479: perf stat of count_eq_u8 called at n = 1, at entry residues 0 and 16, the candidate's and main's.
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3479 EXCLUSIVE_TITLE="GitHub issue #3479: short vectorized calls" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3479
sha256sum -c --quiet images.sha256
for exe in probe-cand-0 probe-cand-16 probe-main-0 probe-main-16; do
 "$HOME/buster-fast-bench/exclusive.sh" timeout 60 taskset -c 2 perf stat -x, -e cycles:u,instructions:u,branches:u,branch-misses:u ./$exe 1 100000000 > $exe.out 2> $exe.perf
done
