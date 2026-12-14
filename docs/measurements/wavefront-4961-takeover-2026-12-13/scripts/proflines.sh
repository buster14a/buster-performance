#!/usr/bin/env bash
# usage: proflines.sh BIN(-g) OUT SYMBOLS : cycles:u by source line within the given symbols, 40 compiles of sqlite3.c
set -euo pipefail
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$(mktemp -d /dev/shm/wfpl.XXXXXX); trap "rm -rf $S" EXIT
taskset -c 2 perf record -q -e cycles:u -c 10000 -o $S/p.data -- bash -c "for i in \$(seq 40); do $1 -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o $S/x.o; done" > /dev/null 2>&1
perf report -q -i $S/p.data --symbols="$3" --sort sym,srcline --stdio 2>/dev/null | head -70 > "$2"
