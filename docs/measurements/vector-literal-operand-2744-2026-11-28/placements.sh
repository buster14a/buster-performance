#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-2744 EXCLUSIVE_TITLE="Compare real lexer literal operands at four placements" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2744
clang=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
mkdir -p placements
printf '%s\n' 'int run_c_lexer_benchmark(int, char**);' 'int main(int n, char** v) { return run_c_lexer_benchmark(n,v); }' > entry.c
for pad in 0 16 32 48; do
 printf '.text\n.p2align 6\n.fill %d,1,0x90\n.section .note.GNU-stack,"",@progbits\n' "$pad" > pad.s
 "$lock" timeout 30 "$clang" -c pad.s -o "pad-$pad.o"
 for side in base head; do
  "$lock" timeout 30 "$clang" -O2 -no-pie entry.c "pad-$pad.o" "$side.o" -o "$side-$pad"
  nm -n "$side-$pad" | awk '$3=="c_tokenize" || $3=="run_c_lexer_benchmark"' > "placements/$side-$pad.address"
 done
 for corpus in file tree; do
  input=$root/buster-2744-mid200.c
  if [[ $corpus == tree ]]; then input=$root/source/src; fi
  for round in 1 2 3; do
   sides=(base head); if (((round+pad/16)%2)); then sides=(head base); fi
   for side in "${sides[@]}"; do
    key=$corpus-$pad-$round-$side
    "$lock" timeout 180 taskset -c 2 "./$side-$pad" "$input" > "placements/$key.out"
    grep -q '^corpus: 0 files differ' "placements/$key.out"
    grep -q '^  c_tokenize ' "placements/$key.out"
   done
  done
 done
done
