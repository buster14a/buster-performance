#!/bin/bash
# priv.sh ROUND SET: the cohorts of cold.sh and warm.sh at 1 and 8 workers with a copy of sqlite3.c a worker (its own
# inode, so its own page-cache pages), inside one hold of the lock: every worker of the other scripts maps the same
# file's pages, and a build's workers don't. pc.* are fresh buster-wf-cc processes (40 compiles a worker), pm.* one warm
# engine a worker (REPS compiles), pn.* the same writing the object to /dev/null.
set -u
cd "$(dirname "$0")"
. ./common.sh
round=${1:?a round}; set_name=${2:?a counter set}
reps=${3:-300}
out=results/priv-$set_name/r$round
mkdir -p "$out/reports" "$SHM" copies
events=$(events_of "$set_name") || exit 1
status=0
hold_notes "$out" before
for i in 0 1 2 3 4 5 6 7; do
    [[ -f copies/sqlite3.w$i.c ]] || cp --reflink=auto "$sqlite/sqlite3.c" "copies/sqlite3.w$i.c" || status=1
    cat "copies/sqlite3.w$i.c" > /dev/null
done
sha256sum "$sqlite/sqlite3.c" copies/sqlite3.w*.c > "$out/copies.txt"
idle "$out" idle 2 || status=1
labels=(pc.thp.w1 pc.nothp.w1 pc.thp.w8 pc.nothp.w8 pm.thp.w1 pm.thp.w8 pn.thp.w1 pn.thp.w8)
n=${#labels[@]}
for ((s = 0; s < n; s += 1)); do
    label=${labels[(s + round * 3) % n]}
    cpus=$(cpus_of "$label") || exit 1
    prefix=$(thp_prefix "$label") || exit 1
    if [[ $label == pc.* ]]; then
        counted "$out" "$label" $prefix "$BIN/allcore" cohort --cpus "$cpus" --loops 40 --label "$label" --out "$out/$label.rows.tsv" --events "$events" \
            -- "$BIN/buster-wf-cc" -O0 -c "${SQLITE_OPTIONS[@]}" "$W/copies/sqlite3.w%w.c" -o "$SHM/$label.w%w.o" || { status=1; echo "$label failed" >&2; }
    else
        object="$SHM/$label.w%w.o"
        [[ $label == pn.* ]] && object=/dev/null
        counted "$out" "$label" $prefix "$BIN/allcore" cohort --cpus "$cpus" --loops 1 --label "$label" --out "$out/$label.rows.tsv" --events "$events" \
            --stderr "$out/reports/$label.w%w.txt" \
            -- /bin/sh -c 'exec "$0" "$@" 1>&2' "$BIN/buster-wf" --bench-warm "$reps" "$W/copies/sqlite3.w%w.c" "$object" "${SQLITE_OPTIONS[@]}" || { status=1; echo "$label failed" >&2; }
    fi
done
echo "$reps" > "$out/reps.txt"
sha256sum "$SHM"/pc.*.o "$SHM"/pm.*.o > "$out/objects.txt"
hold_notes "$out" after
if ((status == 0)); then date -u +%FT%TZ > "$out/.done"; fi
exit $status
