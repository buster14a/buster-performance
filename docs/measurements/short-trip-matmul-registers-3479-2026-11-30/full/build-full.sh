#!/bin/bash
# #3479: the 8 KB harness's images: #3762's harness.c by clang -O2, a pad object, then the kernels' object, which starts
# 0, 16, 32 or 48 bytes past a 64-byte boundary; for main and the candidate (Tier 1's objects in OBJECTS) and clang -O2
# (-ffp-contract=off -ffreestanding, as the earlier records' clang objects), at both targets.
# Usage: build-full.sh OBJECTS OUT   (run from this directory; OBJECTS holds main-TARGET.o and cand-TARGET.o)
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
obj=$(cd "$1" && pwd); out=$2; mkdir -p "$out"; cd "$out"
clang -O2 -I"$here/../harness" -c "$here/../../short-trip-scalar-path-3479-2026-11-29/full/harness.c" -o harness.o
for pad in 0 16 32 48; do
  printf '.text\n.p2align 6\n.fill %d,1,0x90\n.section .note.GNU-stack,"",@progbits\n' $pad > pad-$pad.s
  clang -c pad-$pad.s -o pad-$pad.o
done
for a in znver5 x86-64; do
  clang -O2 -march=$a -ffp-contract=off -ffreestanding -c "$here/../harness/kernels.c" -o clang-$a.o
  for side in main cand clang; do
    o=$obj/$side-$a.o; [ $side = clang ] && o=clang-$a.o
    for pad in 0 16 32 48; do
      clang -no-pie harness.o pad-$pad.o "$o" -lm -o harness-$side-$a-$pad
      first=$(nm -n harness-$side-$a-$pad | awk '$3 ~ /^k_/ {print $1; exit}')
      test $(( 16#$first % 64 )) -eq $pad
    done
  done
done
sha256sum harness-* > images.sha256
