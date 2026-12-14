#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-2829 EXCLUSIVE_TITLE="Match the Lua VM entry address for floating load folds" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3645
lock=$HOME/buster-fast-bench/exclusive.sh
sha256sum -c images.sha256
builds_znver5=()
builds_x86_64=()
source builds.sh
mkdir -p receipts
for workload in arithmetic closures tables calls strings; do
 for arch in znver5 x86-64; do
   args=("${builds_znver5[@]}")
   if [[ $arch == x86-64 ]]; then args=("${builds_x86_64[@]}"); fi
   key=$arch-$workload
   "$lock" timeout 160 taskset -c 2 ../baseline time-runs --runs 8 --warmups 1 "${args[@]}" --list "../2829-programs/scripts/$workload.lua" > "receipts/$key.tmp" 2> "receipts/$key.log"
   grep -q 'done, 0 failed processes' "receipts/$key.tmp"
   test "$(grep -c '^run .*status 0' "receipts/$key.tmp")" -eq 64
   mv "receipts/$key.tmp" "receipts/$key.txt"
 done
done
