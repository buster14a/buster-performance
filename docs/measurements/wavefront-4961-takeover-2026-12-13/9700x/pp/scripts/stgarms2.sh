#!/usr/bin/env bash
# usage: STAGES="PP LEX" stgarms2.sh TREE ROUNDS ARM... : builds the --perf-stages driver from TREE once and runs it on
# sqlite3.c for each environment arm ("-" for none), interleaved over ROUNDS; prints the total and each stage's Pass 1
# cycles (M), instructions (M) and mispredicts (K)
set -uo pipefail
tree="$1"; rounds="$2"; shift 2
STAGES="${STAGES:-PP}"
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$(mktemp -d /dev/shm/wfsa.XXXXXX); trap 'rm -rf "$S"' EXIT
(cd "$tree" && $CC -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc -c tools/wavefront/wf_driver.c -o "$S/d.o")
$CC -O2 -c -DWF_PAD_BYTES=0 "$HOME/buster-fast-bench/wf-4961-claude/wf_pad.c" -o "$S/pad.o"
$CC "$S/pad.o" "$S/d.o" -o "$S/buster-wf" -lm
pat=$(echo "$STAGES" | sed 's/ /|/g')
for r in $(seq "$rounds"); do
  for arm in "$@"; do
    e=$arm; [ "$e" = "-" ] && e="WF_NONE=1"
    env $e taskset -c 2 "$S/buster-wf" --perf-stages 5 "$C/sqlite/sqlite3.c" "$S/x.o" -w "-I$C/sqlite" > "$S/out.txt" 2>&1
    printf "%-14s r%d " "$arm" "$r"
    grep -o "uninstrumented_ref: [0-9.]* ms/iter | cycles=[0-9.]*M" "$S/out.txt" | tr "\n" " "
    awk -v pat="^($pat) " '/^Pass 1/{f=1} f && $0 ~ pat {printf "%s %s %s %s ", $1, $2, $3, $6} /^SUM_STAGES/{if(f){print ""; f=0}}' "$S/out.txt"
  done
done
