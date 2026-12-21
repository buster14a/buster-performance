#!/bin/bash
# kcall.sh LABEL: one warm cohort (m.*: object on tmpfs, n.*: object to /dev/null; 100 compiles in one process a
# worker) under perf record with call chains on its CPUs (cycles, every 100,003), then the kernel symbols and the
# call chains that reach the kernel's page clearing and the mapping calls, as text, inside one hold of the lock.
# The samples themselves are removed.
set -u
cd "$(dirname "$0")"
. ./common.sh
label=${1:?a label}
out=results/kcall
mkdir -p "$out" "$SHM"
status=0
hold_notes "$out" "before $label"
cpus=$(cpus_of "$label") || exit 1
prefix=$(thp_prefix "$label") || exit 1
object="$SHM/k.$label.w%w.o"
[[ $label == n.* ]] && object=/dev/null
command=("$BIN/allcore" cohort --cpus "$cpus" --loops 1 --label "$label" --out "$out/$label.rows.tsv" -- "$BIN/buster-wf" --bench-warm 100 "$sqlite/sqlite3.c" "$object" "${SQLITE_OPTIONS[@]}")
perf record -q -g -a -C "$cpus" -e cycles -c 100003 -o "$SHM/perf.$label.data" -- $prefix "${command[@]}" > "$out/$label.record.txt" 2>&1 || status=1
perf report -i "$SHM/perf.$label.data" --stdio --no-children -g none --sort sym --percent-limit 0.25 2> /dev/null | grep -v '^$' | head -120 > "$out/$label.symbols.txt" || status=1
perf report -i "$SHM/perf.$label.data" --stdio --children -g none --sort sym --percent-limit 0.4 2> /dev/null | grep -v '^$' | grep '\[k\]\|^#' | head -120 > "$out/$label.kernel-inclusive.txt" || status=1
perf report -i "$SHM/perf.$label.data" --stdio --no-children -g caller,0.5,callee,function,percent --sort sym -S clear_page_erms 2> /dev/null | grep -v '^$' | head -150 > "$out/$label.clear-page-callers.txt" || status=1
rm -f "$SHM/perf.$label.data"
hold_notes "$out" "after $label"
if ((status == 0)); then date -u +%FT%TZ > "$out/$label.done"; fi
exit $status
