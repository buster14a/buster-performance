#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/corpus.sh"
TMP="/dev/shm/facts_probe_$$"; mkdir -p "$TMP"; trap 'rm -rf "$TMP"' EXIT
set_corpus sqlite3
CMDFILE="$TMP/cmd.txt"
{ echo "@dir=$RUNDIR"; echo "$BIN/buster-wf-cc-map"; printf '%s\n' "${ARGS[@]}"; } > "$CMDFILE"
taskset -c 15 perf record -q --raw-samples -d -e ibs_op/cnt_ctl=1/ -c 400009 -o "$TMP/p.data" -- env -i PATH=/usr/bin setarch x86_64 -R "$BIN/parrun" 10 2 "$CMDFILE" > "$TMP/parrun.out" 2>&1 || true
cat "$TMP/parrun.out" | tail -3
perf report -D -i "$TMP/p.data" 2>/dev/null | grep -c PERF_RECORD_SAMPLE
perf report -D -i "$TMP/p.data" 2>/dev/null | awk '/raw event: size/ {buf=""} {buf=buf "\n" $0} /dso: .*buster-wf-cc-map/ {n++; if (n==200 || n==201 || n==202) print buf}' | grep -v '^\.  [0-9a-f]\{4\}:' | head -90
echo ----
perf script -i "$TMP/p.data" -F comm,ip,sym,addr,weight,data_src 2>&1 | grep buster-wf | head -12
