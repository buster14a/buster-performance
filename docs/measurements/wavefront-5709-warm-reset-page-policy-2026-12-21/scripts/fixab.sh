#!/bin/bash
# fixab.sh ROUND SET REPS: one round of warm engines (buster-wf --bench-warm, sqlite3.c, objects on /dev/shm), inside
# one hold of the lock: a.* main's driver, b.* the fix's, g.* a second copy of main's (the control), 1 worker on CPU 2
# and 8 workers, huge pages as the host has them (always). The order rotates by round.
set -u
cd "$(dirname "$0")"
. ./common.sh
round=${1:?a round}; set_name=${2:?a counter set}
reps=${3:-300}
out=results/fix-$set_name/r$round
mkdir -p "$out/reports" "$SHM"
events=$(events_of "$set_name") || exit 1
status=0
hold_notes "$out" before
idle "$out" idle 2 || status=1
labels=(a.thp.w1 b.thp.w1 g.thp.w1 a.thp.w8 b.thp.w8 g.thp.w8)
n=${#labels[@]}
for ((s = 0; s < n; s += 1)); do
    label=${labels[(s * 5 + round) % n]}
    cpus=$(cpus_of "$label") || exit 1
    prefix=$(thp_prefix "$label") || exit 1
    case $label in
        a.*) driver=$BIN/wf-base ;;
        b.*) driver=$BIN/wf-head ;;
        g.*) driver=$BIN/wf-base2 ;;
    esac
    counted "$out" "$label" $prefix "$BIN/allcore" cohort --cpus "$cpus" --loops 1 --label "$label" --out "$out/$label.rows.tsv" --events "$events" \
        --stderr "$out/reports/$label.w%w.txt" \
        -- /bin/sh -c 'exec "$0" "$@" 1>&2' "$driver" --bench-warm "$reps" "$sqlite/sqlite3.c" "$SHM/$label.w%w.o" "${SQLITE_OPTIONS[@]}" || { status=1; echo "$label failed" >&2; }
done
echo "$reps" > "$out/reps.txt"
sha256sum "$SHM"/[abg].thp.*.o > "$out/objects.txt"
hold_notes "$out" after
if ((status == 0)); then date -u +%FT%TZ > "$out/.done"; fi
exit $status
