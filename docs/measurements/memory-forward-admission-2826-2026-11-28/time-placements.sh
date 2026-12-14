#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
bin=$(realpath ../2826/placements)
scripts=$(realpath ../2826/scripts)
driver=$(realpath ../baseline)
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-2826 EXCLUSIVE_TITLE="Compare all four frozen memory value-numbering placements with time-runs" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
mkdir -p receipts copies
for work in sqlite arithmetic calls tables strings closures; do
  app=lua
  args=("$scripts/$work.lua")
  if [[ $work == sqlite ]]; then
    app=sqlite
    args=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 "$root/mix1.db")
  fi
  variants=()
  for mode in tier1 variant1; do
    for pad in 0 16 32 48; do
      variants+=(--build "$mode" "$bin/$app-$mode-$pad")
    done
  done
  "$lock" timeout 160 taskset -c 2 "$driver" time-runs --runs 8 --warmups 1 --directory "$root/copies" "${variants[@]}" --list "${args[@]}" > "receipts/$work.tmp" 2> "receipts/$work.log"
  grep -q 'done, 0 failed processes' "receipts/$work.tmp"
  test "$(grep -c '^run .*status 0' "receipts/$work.tmp")" -eq 64
  mv "receipts/$work.tmp" "receipts/$work.txt"
done
