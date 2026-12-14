#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-1344 EXCLUSIVE_TITLE="Measure the Clang O3 reference on the same lexer inputs" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3651
clang=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
"$lock" timeout 90 taskset -c 2 "$clang" -O3 -march=znver5 -Isource/src -fno-asynchronous-unwind-tables -fwrapv -funsigned-char -fno-strict-aliasing -c source/src/buster/compiler/c_lexer_benchmark.c -o clang-o3.o
for pad in 0 16 32 48; do
 printf '.text\n.p2align 6\n.fill %d,1,0x90\n.section .note.GNU-stack,"",@progbits\n' "$pad" > "clang-pad-$pad.s"
 "$lock" timeout 30 "$clang" -c "clang-pad-$pad.s" -o "clang-pad-$pad.o"
 "$lock" timeout 30 "$clang" -O2 -no-pie entry.c "clang-pad-$pad.o" clang-o3.o -o "clang-o3-$pad"
 nm -n "clang-o3-$pad" | awk '$3=="c_tokenize" || $3=="run_c_lexer_benchmark"' > "receipts/clang-o3-$pad.address"
 for corpus in file tree; do
   input=$root/../2744/buster-2744-mid200.c
   if [[ $corpus == tree ]]; then input=$root/source/src; fi
   "$lock" timeout 180 taskset -c 2 "./clang-o3-$pad" "$input" > "receipts/$corpus-$pad-clang-o3.out"
   grep -q '^corpus: 0 files differ' "receipts/$corpus-$pad-clang-o3.out"
 done
done
