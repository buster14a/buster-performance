#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-2829 EXCLUSIVE_TITLE="Measure all 25 floating-memory-fold kernels with explicit contraction at four placements" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3645
clang=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
mkdir -p receipts
sha256sum -c objects.sha256
"$lock" timeout 60 "$clang" -O2 -c suite.c -o suite.o
for pad in 0 16 32 48; do
 printf '.text\n.p2align 6\n.fill %d,1,0x90\n.section .note.GNU-stack,"",@progbits\n' "$pad" > "pad-$pad.s"
 "$lock" timeout 30 "$clang" -c "pad-$pad.s" -o "pad-$pad.o"
done
for arch in znver5 x86-64; do
 "$lock" timeout 45 "$clang" -ffp-contract=on -O2 -march="$arch" -ffreestanding -c ../fixtures/kernels.c -o "clang-$arch.o"
 "$lock" timeout 30 "$clang" -no-pie suite.o "clang-$arch.o" -lm -o "reference-$arch"
 "$lock" timeout 30 taskset -c 2 "./reference-$arch" verify > "receipts/ref-$arch.tsv"
 [[ $(wc -l < "receipts/ref-$arch.tsv") == 25 ]]
 for pad in 0 16 32 48; do
  for mode in default unroll; do
   for side in base head; do
    name="$side-$arch-$mode-$pad"
    "$lock" timeout 30 "$clang" -no-pie suite.o "pad-$pad.o" "$side-$arch-$mode.o" -lm -o "$name"
    nm -n "$name" | awk '$3 ~ /^k_/ {print $1,$3}' > "receipts/$name.address"
   done
   for round in 1 2 3; do
    sides=(base head); if (((round+pad/16)%2)); then sides=(head base); fi
    for side in "${sides[@]}"; do
     name="$side-$arch-$mode-$pad"
     out="receipts/$name-$round.tsv"
     "$lock" timeout 150 taskset -c 2 "./$name" suite > "$out.tmp"
     diff <(awk '{print $1,$NF}' "receipts/ref-$arch.tsv") <(awk '{print $1,$NF}' "$out.tmp")
     mv "$out.tmp" "$out"
    done
   done
  done
 done
done
