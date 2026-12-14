#!/usr/bin/env bash
# usage: run-time.sh OUTDIR REPS  -- (not under the lock: each run takes it) musl and syn batches at three placements,
# arms old (pool on), off (head, --no-preamble-pool) and new (head, pool on), interleaved round by round; then perf stat
set -uo pipefail
out=$(realpath -m "$1"); reps="$2"; mkdir -p "$out"
D=$HOME/buster-fast-bench/4961-records-claude
L=$D/lock.sh
for s in musl syn; do
  for p in 0 1040 2096; do
    $L "4961 records: time $s p$p" 300 "$D/pair-batch.sh" "$out/$s-p$p.raw" "$reps" "$s" "old=$D/bin/old-p$p/buster-wf-cc" "off=$D/bin/head-p$p/buster-wf-cc,--no-preamble-pool" "new=$D/bin/head-p$p/buster-wf-cc" > "$out/$s-p$p.txt" 2>&1
  done
done
for s in musl syn; do
  $L "4961 records: perf stat $s" 300 "$D/perfstat.sh" "$s" 0 > "$out/perfstat-$s-p0.txt" 2>&1
done
echo done > "$out/DONE"
