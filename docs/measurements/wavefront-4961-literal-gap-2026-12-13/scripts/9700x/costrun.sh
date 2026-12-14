#!/usr/bin/env bash
# usage: costrun.sh ROUNDS BIN... -- instructions:u and cycles:u medians of sqlite3.c, interleaved, for bin/<BIN>/buster-wf-cc
D=$HOME/buster-fast-bench/4961-erff-claude; C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
rounds=$1; shift
S=$(mktemp -d /dev/shm/claude4961c.XXXXXX); trap 'rm -rf "$S"' EXIT
for b in "$@"; do cp --reflink=never $D/bin/$b/buster-wf-cc $S/$b; done; sync
for r in $(seq 1 $rounds); do for b in "$@"; do
  perf stat -x, -e instructions:u,cycles:u -o $S/$b.$r taskset -c 2 $S/$b -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o $S/o.o
done; done
med() { sort -n | awk '{a[NR]=$1} END {print a[int((NR+1)/2)]}'; }
for b in "$@"; do echo "$b instructions $(cat $S/$b.* | awk -F, '/instructions/ {print $1}' | med) cycles $(cat $S/$b.* | awk -F, '/cycles/ {print $1}' | med)"; done
