#!/usr/bin/env bash
# usage: prof.sh BIN OUTPREFIX : cycles:u and mispredicts by symbol over 40 cold compiles of sqlite3.c
set -euo pipefail
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$(mktemp -d /dev/shm/wfprof.XXXXXX); trap "rm -rf $S" EXIT
cp "$1" $S/cc
for ev in cycles:u branch-misses:u; do
  taskset -c 2 perf record -q -e $ev -c 20000 -o $S/p.data -- bash -c "for i in \$(seq 40); do $S/cc -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o $S/x.o; done" 2>/dev/null
  perf report -q -i $S/p.data --sort symbol --stdio 2>/dev/null | head -45 > "$2-${ev%%:*}.txt"
done
