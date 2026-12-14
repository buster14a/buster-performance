#!/usr/bin/env bash
# usage: stages.sh OUTDIR PAD TREE OUT.txt [extra flags...] : builds the measurement --perf-stages driver from TREE
# with a padding object linked first (so PAD moves the code) and runs 5 reps on sqlite3.c into OUT.txt
set -euo pipefail
outdir="$1"; pad="$2"; tree="$3"; res="$4"; shift 4
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
mkdir -p "$outdir"
$CC -O2 -c -DWF_PAD_BYTES="$pad" "$HOME/buster-fast-bench/wf-4961-claude/wf_pad.c" -o "$outdir/pad.o"
(cd "$tree" && $CC -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc "$@" -c tools/wavefront/wf_driver.c -o "$outdir/wf_driver.o")
$CC "$outdir/pad.o" "$outdir/wf_driver.o" -o "$outdir/buster-wf" -lm
taskset -c 2 "$outdir/buster-wf" --perf-stages 5 "$C/sqlite/sqlite3.c" /dev/shm/wfst.o -w "-I$C/sqlite" > "$res" 2>&1
