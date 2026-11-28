#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-2700 EXCLUSIVE_TITLE="Compare LEA dependency chains on Zen 5" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2700
lock=$HOME/buster-fast-bench/exclusive.sh
clang=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
"$lock" timeout 30 "$clang" -Wall -Wextra -Werror -O3 -march=znver5 micro.c -o micro
mkdir -p receipts
for r in 1 2 3 4 5; do
 for ((pair=0; pair<6; pair++)); do
  for s in 0 1; do
   k=$((pair*2+((r+s)%2)))
   "$lock" timeout 30 taskset -c 2 perf stat -x, -e cycles:u,instructions:u -o "receipts/$r-$k.perf" ./micro "$k" > "receipts/$r-$k.out"
  done
  cmp "receipts/$r-$((pair*2)).out" "receipts/$r-$((pair*2+1)).out"
 done
done
