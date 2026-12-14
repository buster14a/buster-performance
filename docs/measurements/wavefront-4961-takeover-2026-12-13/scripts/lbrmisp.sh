#!/usr/bin/env bash
# usage: lbrmisp.sh BIN(-g) OUT SYMBOLS : mispredicted branches by source line of the branch itself, from branch
#   records (perf record -b), 40 compiles of sqlite3.c; counts only records flagged mispredicted
set -uo pipefail
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$(mktemp -d /dev/shm/wflbr.XXXXXX)
trap 'rm -rf "$S"' EXIT
taskset -c 2 perf record -q -b -e cycles:u -c 20000 -o "$S/p.data" -- bash -c "for i in \$(seq 40); do $1 -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o $S/x.o; done" > "$S/rec.log" 2>&1
cat "$S/rec.log" | head -3
perf report -i "$S/p.data" -b --comm buster-wf --symbols="$3" --sort mispredict,srcline_from --stdio 2>/dev/null > "$S/full.txt"
grep -E '^ +[0-9.]+% +Y ' "$S/full.txt" | head -50 > "$2"
grep -cE '^ +[0-9.]+% +Y ' "$S/full.txt" >> "$2"
