#!/usr/bin/env bash
# usage: annot.sh BIN(-g) OUT EVENT SYMBOL : per-instruction EVENT samples in SYMBOL (lines at >= 0.8% of the symbol), 40 compiles of sqlite3.c
set -uo pipefail
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$(mktemp -d /dev/shm/wfan.XXXXXX)
trap 'rm -rf "$S"' EXIT
taskset -c 2 perf record -q -e "$3" -c 500 -o "$S/p.data" -- bash -c "for i in \$(seq 40); do $1 -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o $S/x.o; done" > /dev/null 2>&1
perf annotate -i "$S/p.data" --stdio -l "$4" > "$S/full.txt" 2>/dev/null
awk '$1 ~ /^[0-9.]+$/ && $1+0 >= 0.8' "$S/full.txt" > "$2"
grep -c . "$S/full.txt" >> "$2"
