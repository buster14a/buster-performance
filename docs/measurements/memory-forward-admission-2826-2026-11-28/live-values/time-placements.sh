#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
bin=$(realpath placements)
scripts=$(realpath ../2826/scripts)
driver=$(realpath ../baseline)
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-2826 EXCLUSIVE_TITLE="Measure local live-value forwarding at four placements with time-runs" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
mkdir -p placements/timings copies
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
  "$lock" timeout 160 taskset -c 2 "$driver" time-runs --runs 8 --warmups 1 --directory "$root/copies" "${variants[@]}" --list "${args[@]}" > "placements/timings/$work.tmp" 2> "placements/timings/$work.log"
  grep -q 'done, 0 failed processes' "placements/timings/$work.tmp"
  test "$(grep -c '^run .*status 0' "placements/timings/$work.tmp")" -eq 64
  mv "placements/timings/$work.tmp" "placements/timings/$work.txt"
done
