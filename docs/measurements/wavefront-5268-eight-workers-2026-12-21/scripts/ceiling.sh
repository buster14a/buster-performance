#!/bin/bash
# ceiling.sh MODE: the host's DRAM bandwidth under a stream on 1 worker (CPU 2) and on 8, inside one hold of the lock
# (all-core-design-672-2026-11-12's ceiling.sh): `allcore membw`, 1 GB a worker, 2 s, the controllers read every 100 ms.
set -u
cd "$(dirname "$0")"
. ./common.sh
mode=${1:?a mode}
out=results/ceiling
mkdir -p "$out"
status=0
hold_notes "$out" "before $mode"
for workers in w1 w8; do
    cpus=$(cpus_of "x.$workers")
    perf stat -a -x, -I 100 -o "$out/$mode.$workers.intervals.csv" -e "$UMC" -- "$BIN/allcore" membw --cpus "$cpus" --mode "$mode" > "$out/$mode.$workers.tsv" || status=1
done
if ((status == 0)); then date -u +%FT%TZ > "$out/$mode.done"; fi
exit $status
