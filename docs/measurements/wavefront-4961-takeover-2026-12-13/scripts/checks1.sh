#!/usr/bin/env bash
# usage: checks1.sh OUTDIR : headers_200 floor, empty batch, cold kernel cycles across the M2 commits, LEX on sqlite3.i
set -uo pipefail
out=$(realpath -m "$1"); mkdir -p "$out"
D=$HOME/buster-fast-bench/wf-4961-claude
B=$D/bin/wf_bench
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SY=$HOME/buster-fast-bench/wf-vs-tape-agy/synth
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
S=$(mktemp -d /dev/shm/wfchk.XXXXXX)
trap 'rm -rf "$S"' EXIT
cp --reflink=never $D/bin/h4/buster-wf-cc "$S/cc"; sync
# 1. the header once plus all 200 unit bodies in one unit
{ echo '#include "syn_api.h"'; for f in $(ls "$SY"/syn_headers_200/*.c); do grep -v '^#include "syn_api.h"' "$f"; done; } > "$S/combined.c"
$B --reps 21 --label headers_once_200_bodies --raw "$out/combined.raw" -- "$S/cc" -c -w "-I$SY/syn_headers_200/inc" "$S/combined.c" -o "$S/c.o"
# 2. per-unit fixed cost: 500 empty units in one process
mkdir -p "$S/b"; cd "$S/b" || exit 1
$B --reps 21 --label batch_empty_500 --raw "$out/empty.raw" -- "$S/cc" -c -w $(ls "$SY"/syn_empty_500/*.c)
cd "$S" || exit 1
# 3. cold kernel cycles and faults of sqlite3.c across the M2 commits (the previous session's binaries, read only)
for b in m0 m21 m22 m23 m24 m25 m26 m26b; do
  cp --reflink=never "$HOME/buster-fast-bench/wf-m2/bin-cc-$b" "$S/k-$b"; sync
  $B --reps 5 --perf-reps 5 --label "kernel_$b" -- "$S/k-$b" -c -w "-I$C/sqlite" "$C/sqlite/sqlite3.c" -o "$S/k.o"
done
$B --reps 5 --perf-reps 5 --label kernel_head -- "$S/cc" -c -w "-I$C/sqlite" "$C/sqlite/sqlite3.c" -o "$S/k.o"
# 4. stage counters on preprocessed sqlite3.i (staged clang -E -P)
$CC -E -P "-I$C/sqlite" "$C/sqlite/sqlite3.c" > "$S/sqlite3.i"
sha256sum "$S/sqlite3.i" | cut -c1-16
taskset -c 2 $D/bin/h4/buster-wf --perf-stages 5 "$S/sqlite3.i" "$S/i.o" -w > "$out/stages-sqlite3i.txt" 2>&1
grep -E "uninstrumented_ref|^(LEX|INTERN|PP|STRUCT|FILE_SCOPE|FUNC_BODY|ENCODE|ELF_WRITE|SUM_STAGES) " "$out/stages-sqlite3i.txt" | head -10
