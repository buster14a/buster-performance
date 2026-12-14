#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
programs=$(realpath ../2829-programs)
driver=$(realpath ../baseline)
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-2829 EXCLUSIVE_TITLE="Compare SQLite and Lua on both generated targets with time-runs" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3645
mkdir -p receipts
for name in speedtest1 arithmetic calls tables strings closures; do
  app=lua
  args=("$programs/scripts/$name.lua")
  if [[ $name == speedtest1 ]]; then
    app=speedtest1
    args=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 "$root/mix1.db")
  fi
  variants=()
  for arch in znver5 x86-64; do
    for side in base head; do
      variants+=(--build "$side-$arch" "$programs/$side-$arch/$app")
    done
  done
  "$lock" timeout 150 taskset -c 2 "$driver" time-runs --runs 8 --warmups 1 "${variants[@]}" --list "${args[@]}" > "receipts/$name.tmp" 2> "receipts/$name.log"
  grep -q 'done, 0 failed processes' "receipts/$name.tmp"
  test "$(grep -c '^run .*status 0' "receipts/$name.tmp")" -eq 32
  mv "receipts/$name.tmp" "receipts/$name.txt"
done
