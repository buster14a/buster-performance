#!/bin/bash
# kprof.sh LABEL: one cohort under perf record on its CPUs (cycles, both modes, every 100,003), then perf report's
# symbols and objects as text, inside one hold of the lock. LABEL is a cold cohort (c.*: 100 compiles a worker) or a
# warm one (m.*: 150 compiles in one process a worker). The samples themselves are removed.
set -u
cd "$(dirname "$0")"
. ./common.sh
label=${1:?a label}
out=results/kprof
mkdir -p "$out" "$SHM"
status=0
hold_notes "$out" "before $label"
cpus=$(cpus_of "$label") || exit 1
prefix=$(thp_prefix "$label") || exit 1
if [[ $label == c.* ]]; then
    command=("$BIN/allcore" cohort --cpus "$cpus" --loops 100 --label "$label" --out "$out/$label.rows.tsv" -- "$BIN/buster-wf-cc" -O0 -c "${SQLITE_OPTIONS[@]}" "$sqlite/sqlite3.c" -o "$SHM/k.$label.w%w.o")
else
    command=("$BIN/allcore" cohort --cpus "$cpus" --loops 1 --label "$label" --out "$out/$label.rows.tsv" -- "$BIN/buster-wf" --bench-warm 150 "$sqlite/sqlite3.c" "$SHM/k.$label.w%w.o" "${SQLITE_OPTIONS[@]}")
fi
perf record -q -a -C "$cpus" -e cycles -c 100003 -o "$SHM/perf.$label.data" -- $prefix "${command[@]}" > "$out/$label.record.txt" 2>&1 || status=1
perf report -i "$SHM/perf.$label.data" --stdio --sort sym --percent-limit 0.25 2> /dev/null | grep -v '^$' | head -150 > "$out/$label.symbols.txt" || status=1
perf report -i "$SHM/perf.$label.data" --stdio --sort dso --percent-limit 0.1 2> /dev/null | grep -v '^$' | head -40 > "$out/$label.objects.txt" || status=1
perf report -i "$SHM/perf.$label.data" --stdio --sort comm --percent-limit 0.1 2> /dev/null | grep -v '^$' | head -40 > "$out/$label.commands.txt" || status=1
rm -f "$SHM/perf.$label.data"
hold_notes "$out" "after $label"
if ((status == 0)); then date -u +%FT%TZ > "$out/$label.done"; fi
exit $status
