#!/bin/bash
# tile.sh ROUND SET: one warm engine a worker (buster-wf --bench-warm, the object to /dev/null, a copy of sqlite3.c a
# worker) at 1 and 8 workers for three tile targets below the default 49,152 tokens, inside one hold of the lock:
# what the stream buffers' size costs when eight engines share the L3. Labels tNN.thp.wN, NN the target in thousands.
set -u
cd "$(dirname "$0")"
. ./common.sh
round=${1:?a round}; set_name=${2:?a counter set}
reps=${3:-300}
out=results/tile-$set_name/r$round
mkdir -p "$out/reports" "$SHM"
events=$(events_of "$set_name") || exit 1
status=0
hold_notes "$out" before
idle "$out" idle 2 || status=1
labels=(t8.thp.w1 t8.thp.w8 t16.thp.w1 t16.thp.w8 t24.thp.w1 t24.thp.w8 t98.thp.w1 t98.thp.w8)
n=${#labels[@]}
for ((s = 0; s < n; s += 1)); do
    label=${labels[(s + round * 2) % n]}
    cpus=$(cpus_of "$label") || exit 1
    target=${label%%.*}; target=$((${target#t} * 1024))
    counted "$out" "$label" "$BIN/allcore" cohort --cpus "$cpus" --loops 1 --label "$label" --out "$out/$label.rows.tsv" --events "$events" \
        --stderr "$out/reports/$label.w%w.txt" \
        -- /bin/sh -c 'exec "$0" "$@" 1>&2' "$BIN/buster-wf" --bench-warm "$reps" "$W/copies/sqlite3.w%w.c" /dev/null "${SQLITE_OPTIONS[@]}" --tile-target "$target" || { status=1; echo "$label failed" >&2; }
done
echo "$reps" > "$out/reps.txt"
hold_notes "$out" after
if ((status == 0)); then date -u +%FT%TZ > "$out/.done"; fi
exit $status
