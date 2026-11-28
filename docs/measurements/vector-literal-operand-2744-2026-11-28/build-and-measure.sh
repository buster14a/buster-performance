#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$PWD
clang=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-2744 EXCLUSIVE_TITLE="Measure the remaining folded literal in the self-built lexer" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2744
mkdir -p receipts
cd source
git apply ../buster-2744-fold.patch
"$lock" timeout 480 env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release > ../build.log 2>&1
cd "$d"
printf '%s\n' 'int run_c_lexer_benchmark(int, char**);' 'int main(int n, char** v) { return run_c_lexer_benchmark(n,v); }' > entry.c
flags=(-fno-asynchronous-unwind-tables -march=znver5 -Isource/src -fwrapv -funsigned-char -fno-strict-aliasing)
for side in base head clang; do
 if [[ $side == clang ]]; then cc=("$clang" -O2); else bin=../baseline; [[ $side != head ]] || bin=source/build/compiler; cc=("$bin" --tier1 --tier1-strict --verify --tier1-report); fi
 "$lock" timeout 45 taskset -c 2 "${cc[@]}" "${flags[@]}" -c source/src/buster/compiler/c_lexer_benchmark.c -o "$side.o" > "receipts/$side-compile.log" 2>&1
 "$lock" timeout 45 "$clang" -no-pie -O2 entry.c "$side.o" -o "$side"
done
for workload in file tree; do
 input=buster-2744-mid200.c
 [[ $workload != tree ]] || input=source/src
 "$lock" timeout 180 taskset -c 2 ./clang "$input" > "receipts/$workload-clang.out"
 for round in 1 2 3 4 5; do
  modes=(base head)
  if ((round%2)); then modes=(head base); fi
  for mode in "${modes[@]}"; do
   "$lock" timeout 180 taskset -c 2 perf stat -x, -e cycles:u,instructions:u -o "receipts/$workload-$round-$mode.perf" "./$mode" "$input" > "receipts/$workload-$round-$mode.out"
  done
 done
done
