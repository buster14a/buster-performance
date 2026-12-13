#!/usr/bin/env bash
# usage: proflines2.sh BIN(-g) OUT EVENT SYMBOLS : EVENT samples by source line within SYMBOLS, 40 compiles of sqlite3.c
set -uo pipefail
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$(mktemp -d /dev/shm/wfpl.XXXXXX)
trap 'rm -rf "$S"' EXIT
taskset -c 2 perf record -q -e "$3" -c 1000 -o "$S/p.data" -- bash -c "for i in \$(seq 40); do $1 -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o $S/x.o; done" > /dev/null 2>&1
perf report -q -i "$S/p.data" --comm buster-wf --symbols="$4" --sort sym,srcline --stdio > "$S/full.txt" 2>/dev/null
head -80 "$S/full.txt" > "$2"
