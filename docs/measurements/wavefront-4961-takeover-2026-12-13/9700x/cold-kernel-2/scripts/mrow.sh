#!/usr/bin/env bash
# usage: mrow.sh ROUNDS BIN... : the M2 table's cold sqlite3.c row (wf_bench --reps 11 --perf-reps 5), interleaved over
# binaries and rounds; a binary given as PIN:path runs under taskset -c 2
set -uo pipefail
rounds="$1"; shift
B=$HOME/buster-fast-bench/wf-4961-claude/bin/wf_bench
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$(mktemp -d /dev/shm/wfmr.XXXXXX); trap 'rm -rf "$S"' EXIT
mkdir -p "$S/o"
k=0; for b in "$@"; do cp --reflink=never "${b#PIN:}" "$S/cc$k"; k=$((k+1)); done; sync
for r in $(seq "$rounds"); do
  k=0
  for b in "$@"; do
    pre=""; case "$b" in PIN:*) pre="taskset -c 2";; esac
    printf "r%d b%d %s " "$r" "$k" "$(basename "$(dirname "${b#PIN:}")")${pre:+ pinned}"
    $pre $B --reps 11 --perf-reps 5 --bytes 9507037 --label sqlite3_c -- "$S/cc$k" -c -w "-I$C/sqlite" "$C/sqlite/sqlite3.c" -o "$S/o/a.o" 2>&1 | tr '\n' ' ' | grep -o "med=[^|]*|.*" | head -c 400; echo
    k=$((k+1))
  done
done
