#!/bin/bash
# ab.sh ROUND SET REPS: one round of the warm cohorts with bin/buster-wf-ab, inside one hold of the lock: a.* without
# and b.* with BUSTER_WF_AB_NOHUGE (the anonymous range that replaces a mapped source is marked MADV_NOHUGEPAGE again),
# 1 worker on CPU 2 and 8 workers, huge pages as the host has them (always). Same executable in both arms.
set -u
cd "$(dirname "$0")"
. ./common.sh
round=${1:?a round}; set_name=${2:?a counter set}
reps=${3:-300}
out=results/ab-$set_name/r$round
mkdir -p "$out/reports" "$SHM"
events=$(events_of "$set_name") || exit 1
status=0
hold_notes "$out" before
idle "$out" idle 2 || status=1
labels=(a.thp.w1 b.thp.w1 a.thp.w8 b.thp.w8 b.thp.w1 a.thp.w1 b.thp.w8 a.thp.w8)
n=4
for ((s = 0; s < n; s += 1)); do
    label=${labels[(s + round) % n + (round % 2) * 4]}
    cpus=$(cpus_of "$label") || exit 1
    prefix=$(thp_prefix "$label") || exit 1
    arm=BUSTER_WF_AB_OFF=1
    [[ $label == b.* ]] && arm=BUSTER_WF_AB_NOHUGE=1
    counted "$out" "$label" $prefix "$BIN/allcore" cohort --cpus "$cpus" --loops 1 --label "$label" --out "$out/$label.rows.tsv" --events "$events" \
        --stderr "$out/reports/$label.w%w.txt" \
        -- /usr/bin/env "$arm" /bin/sh -c 'exec "$0" "$@" 1>&2' "$BIN/buster-wf-ab" --bench-warm "$reps" "$sqlite/sqlite3.c" "$SHM/$label.w%w.o" "${SQLITE_OPTIONS[@]}" || { status=1; echo "$label failed" >&2; }
done
echo "$reps" > "$out/reps.txt"
sha256sum "$SHM"/[ab].thp.*.o > "$out/objects.txt"
hold_notes "$out" after
if ((status == 0)); then date -u +%FT%TZ > "$out/.done"; fi
exit $status
