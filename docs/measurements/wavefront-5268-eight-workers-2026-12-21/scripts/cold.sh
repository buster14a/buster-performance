#!/bin/bash
# cold.sh ROUND SET: one round of sqlite3.c's -c as fresh buster-wf-cc processes, inside one hold of the lock: 1 worker
# on CPU 2, 1 on CPU 5, then 2, 4 and 8 (one a physical core), with transparent huge pages as the host sets them (thp)
# and under PR_SET_THP_DISABLE (nothp), in an order rotated by ROUND. Each cohort is 40 compiles a worker one after
# another, each run counted by SET's counters, and the cohort by the memory controllers on every CPU.
set -u
cd "$(dirname "$0")"
. ./common.sh
round=${1:?a round}; set_name=${2:?a counter set}
out=results/cold-$set_name/r$round
mkdir -p "$out" "$SHM"
events=$(events_of "$set_name") || exit 1
status=0
hold_notes "$out" before
idle "$out" idle 2 || status=1
labels=(c.thp.w1 c.nothp.w1 c.thp.w1b c.nothp.w1b c.thp.w2 c.nothp.w2 c.thp.w4 c.nothp.w4 c.thp.w8 c.nothp.w8)
n=${#labels[@]}
for ((s = 0; s < n; s += 1)); do
    label=${labels[(s + round * 3) % n]}
    cpus=$(cpus_of "$label") || exit 1
    prefix=$(thp_prefix "$label") || exit 1
    counted "$out" "$label" $prefix "$BIN/allcore" cohort --cpus "$cpus" --loops 40 --label "$label" --out "$out/$label.rows.tsv" --events "$events" \
        -- "$BIN/buster-wf-cc" -O0 -c "${SQLITE_OPTIONS[@]}" "$sqlite/sqlite3.c" -o "$SHM/$label.w%w.o" || { status=1; echo "$label failed" >&2; }
done
sha256sum "$SHM"/c.*.o > "$out/objects.txt"
hold_notes "$out" after
if ((status == 0)); then date -u +%FT%TZ > "$out/.done"; fi
exit $status
