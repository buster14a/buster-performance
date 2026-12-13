#!/usr/bin/env bash
# usage: krows.sh ROUNDS BIN... : interleaved perf stat (kernel/user cycles, faults) of sqlite3.c and raddbg-assets.c
# cold, then wf_bench per-process lists (c-testsuite, empty units) for each binary
set -uo pipefail
rounds="$1"; shift
W=$HOME/buster-fast-bench/wf-4961-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
R=$HOME/buster-fast-bench/wf-vs-tape-agy/rad/raddebugger-tape-5b0d5f6
SY=$HOME/buster-fast-bench/wf-vs-tape-agy/synth
CT=$HOME/buster-fast-bench/wf-c-testsuite/tests/single-exec
S=$(mktemp -d /dev/shm/wfkr.XXXXXX); trap 'rm -rf "$S"' EXIT
mkdir -p "$S/o"
k=0; for b in "$@"; do cp --reflink=never "$b" "$S/b$k"; k=$((k+1)); done; sync
for r in $(seq "$rounds"); do
  for j in $(seq 0 $((k-1))); do
    for u in sqlite assets; do
      if [ $u = sqlite ]; then a="-c -w -I$C/sqlite $C/sqlite/sqlite3.c -o $S/o/a.o"; else a="-c -w $R/raddbg-assets.c -o $S/o/c.o"; fi
      printf "%-7s b%d r%d " $u $j $r
      taskset -c 2 perf stat -x, -e cycles:k,cycles:u,page-faults,task-clock -r 15 $S/b$j $a 2>&1 >/dev/null | cut -d, -f1 | tr "\n" " "; echo
    done
  done
done
ls "$CT"/*.c | sed "s|^|CC -c -w -o $S/o/t.o |" > "$S/ctest.lst"
ls "$SY"/syn_empty_500/*.c | sed "s|^|CC -c -w -o $S/o/e.o |" > "$S/empty.lst"
for j in $(seq 0 $((k-1))); do
  for x in ctest empty; do
    sed "s|^CC|$S/b$j|" "$S/$x.lst" > "$S/$x-$j.lst"
    $W/bin/wf_bench --reps 5 --label "perproc_${x}_b$j" --perproc-list "$S/$x-$j.lst" 2>&1 | grep -o "perproc.*med=[^|]*" 
  done
done
