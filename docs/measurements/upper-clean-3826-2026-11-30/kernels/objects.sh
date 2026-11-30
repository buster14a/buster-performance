#!/bin/bash
# #3826: #3479's 25 kernels (../../short-trip-matmul-registers-3479-2026-11-30/harness/kernels.c) by main's compiler
# (main, and scalar: --tier1-passes=-vectorize) and the candidate's (cand, also with --verify), at znver5 and x86-64, as
# #3479's records built them; and each object's vzeroupper count by function. Usage: objects.sh BASE CAND OUT
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
base=$(realpath "$1"); cand=$(realpath "$2"); out=$3; mkdir -p "$out"; cd "$out"
src=$here/../../short-trip-matmul-registers-3479-2026-11-30/harness/kernels.c
for a in znver5 x86-64; do
  flags=(--tier1 --tier1-strict -O2 -ffp-contract=off -march=$a -ffreestanding -c)
  "$base" "${flags[@]}" --tier1-passes=-vectorize "$src" -o scalar-$a.o
  "$base" "${flags[@]}" "$src" -o main-$a.o
  "$cand" "${flags[@]}" --verify "$src" -o cand-$a.o
  "$cand" "${flags[@]}" "$src" -o cand-$a.o
  for side in main cand; do
    objdump -d --no-show-raw-insn $side-$a.o | awk -v side=$side -v a=$a '/^[0-9a-f]+ <.*>:$/ {f = $2; gsub(/[<>:]/, "", f)} /vzeroupper/ {n[f]++} END {for (k in n) print side, a, k, n[k]}' | sort
  done
done > vzeroupper.txt
sha256sum *.o > sha256.txt
