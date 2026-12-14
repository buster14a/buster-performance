#!/usr/bin/env bash
# usage: stages.sh OUT -- --perf-stages 5 of sqlite3.c for base and fix6 buster-wf, twice each, interleaved
D=$HOME/buster-fast-bench/4961-erff-claude; out="$1"; mkdir -p "$out"; C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$(mktemp -d /dev/shm/claude4961s.XXXXXX); trap 'rm -rf "$S"' EXIT
cp --reflink=never $D/bin/base/buster-wf $S/base; cp --reflink=never $D/bin/fix6/buster-wf $S/fix; sync
for r in 1 2; do for arm in base fix; do
  taskset -c 2 $S/$arm --perf-stages 5 $C/sqlite/sqlite3.c $S/o.o -w -I$C/sqlite > $out/$arm.$r.txt 2>&1
done; done
