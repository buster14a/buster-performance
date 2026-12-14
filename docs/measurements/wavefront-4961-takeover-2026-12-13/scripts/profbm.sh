#!/usr/bin/env bash
# usage: profbm.sh BIN OUT : retired mispredicted branches by symbol and by branch address, 40 cold compiles of sqlite3.c
set -euo pipefail
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$(mktemp -d /dev/shm/wfprofbm.XXXXXX); trap "rm -rf $S" EXIT
cp "$1" $S/cc
taskset -c 2 perf record -q -e branch-misses:u -c 2000 -o $S/p.data -- bash -c "for i in \$(seq 40); do $S/cc -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o $S/x.o; done" > /dev/null 2>&1
perf report -q -i $S/p.data --sort symbol --stdio 2>/dev/null | head -30 > "$2-sym.txt"
perf report -q -i $S/p.data --sort symbol,srcline --stdio 2>/dev/null | head -60 > "$2-addr.txt" || true
