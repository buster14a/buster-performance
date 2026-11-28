#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-2700 EXCLUSIVE_TITLE="Compare short and index-only encodings for 2*x + disp8" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3709
lock=$HOME/buster-fast-bench/exclusive.sh
clang=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
"$lock" timeout 30 "$clang" -O3 -march=znver5 -Wall -Wextra -Werror double.c -o double
mkdir -p double-receipts
for r in 1 2 3 4 5; do
 modes=(7 12)
 if ((r%2)); then modes=(12 7); fi
 for k in "${modes[@]}"; do
  "$lock" timeout 30 taskset -c 2 perf stat -x, -e cycles:u,instructions:u -o "double-receipts/$r-$k.perf" ./double "$k" > "double-receipts/$r-$k.out"
 done
 cmp "double-receipts/$r-7.out" "double-receipts/$r-12.out"
done
