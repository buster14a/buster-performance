#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
r=$PWD
export EXCLUSIVE_OWNER=codex-2829 EXCLUSIVE_TITLE="Compare SQLite at five placements after restoring both original Lua executables" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3645
if (( $# == 0 )); then
 sha256sum -c images.sha256 > validated-hashes.txt
 exec "$HOME/buster-fast-bench/exclusive.sh" timeout 420 taskset -c 2 bash "$r/run.sh" locked
fi
mkdir -p receipts
for pad in ordinary 0 16 32 48; do
 builds=()
 for arch in znver5 x86-64; do
  for side in base head; do
   label="$side-$arch"
   name="$label-$pad"
   nm -n "$name" | awk '$3=="sqlite3VdbeExec" {print}' > "receipts/$name.address"
   "./$name" --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify "$r/verify.db" > "receipts/$name.verify"
   grep -qx 'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739' "receipts/$name.verify"
   builds+=(--build "$label" "$r/$name")
  done
 done
 ../baseline time-runs --runs 8 --warmups 1 "${builds[@]}" --list --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 "$r/test.db" > "receipts/$pad.timing" 2> "receipts/$pad.log"
 grep -q 'time-runs: done, 0 failed processes' "receipts/$pad.timing"
 test "$(grep -c '^run .*status 0' "receipts/$pad.timing")" -eq 32
done
