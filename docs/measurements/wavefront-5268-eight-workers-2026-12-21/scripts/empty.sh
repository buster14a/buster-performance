#!/bin/bash
# empty.sh ROUND: what a process costs before it compiles anything: `int x;` as fresh buster-wf-cc processes, 1 worker
# and 8, thp and nothp, 200 runs a worker, inside one hold of the lock.
set -u
cd "$(dirname "$0")"
. ./common.sh
round=${1:?a round}
out=results/empty/r$round
mkdir -p "$out" "$SHM"
events=$(events_of basic) || exit 1
status=0
hold_notes "$out" before
printf 'int x;\n' > "$SHM/empty.c"
for label in e.thp.w1 e.nothp.w1 e.thp.w8 e.nothp.w8; do
    cpus=$(cpus_of "$label") || exit 1
    prefix=$(thp_prefix "$label") || exit 1
    counted "$out" "$label" $prefix "$BIN/allcore" cohort --cpus "$cpus" --loops 200 --label "$label" --out "$out/$label.rows.tsv" --events "$events" \
        -- "$BIN/buster-wf-cc" -O0 -c "$SHM/empty.c" -o "$SHM/$label.w%w.o" || { status=1; echo "$label failed" >&2; }
done
hold_notes "$out" after
if ((status == 0)); then date -u +%FT%TZ > "$out/.done"; fi
exit $status
