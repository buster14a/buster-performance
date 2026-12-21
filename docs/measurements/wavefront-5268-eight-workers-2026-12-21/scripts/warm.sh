#!/bin/bash
# warm.sh ROUND SET: one round of sqlite3.c compiled again and again by one warm engine a worker (buster-wf --bench-warm:
# one untimed compile, then REPS compiles after wf_engine_reset_warm, each reading the source and writing the object),
# inside one hold of the lock: the engines stay, so nothing is mapped, zeroed or started for a compile. 1 worker on
# CPU 2, 1 on CPU 5, then 2, 4 and 8; 1 and 8 under PR_SET_THP_DISABLE; and 1 and 8 writing the object to /dev/null (n.*). A run is one whole process (the engine's
# start and its untimed compile are in its counters: 1 part in REPS + 1); its own stage report is in OUT/reports/.
set -u
cd "$(dirname "$0")"
. ./common.sh
round=${1:?a round}; set_name=${2:?a counter set}
reps=${3:-300}
out=results/warm-$set_name/r$round
mkdir -p "$out/reports" "$SHM"
events=$(events_of "$set_name") || exit 1
status=0
hold_notes "$out" before
idle "$out" idle 2 || status=1
labels=(m.thp.w1 m.thp.w1b m.thp.w2 m.thp.w4 m.thp.w8 m.nothp.w1 m.nothp.w8 n.thp.w1 n.thp.w8)
n=${#labels[@]}
for ((s = 0; s < n; s += 1)); do
    label=${labels[(s + round * 2) % n]}
    cpus=$(cpus_of "$label") || exit 1
    prefix=$(thp_prefix "$label") || exit 1
    object="$SHM/$label.w%w.o"
    [[ $label == n.* ]] && object=/dev/null
    counted "$out" "$label" $prefix "$BIN/allcore" cohort --cpus "$cpus" --loops 1 --label "$label" --out "$out/$label.rows.tsv" --events "$events" \
        --stderr "$out/reports/$label.w%w.txt" \
        -- /bin/sh -c 'exec "$0" "$@" 1>&2' "$BIN/buster-wf" --bench-warm "$reps" "$sqlite/sqlite3.c" "$object" "${SQLITE_OPTIONS[@]}" || { status=1; echo "$label failed" >&2; }
done
echo "$reps" > "$out/reps.txt"
sha256sum "$SHM"/m.*.o > "$out/objects.txt"
hold_notes "$out" after
if ((status == 0)); then date -u +%FT%TZ > "$out/.done"; fi
exit $status
