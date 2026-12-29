#!/usr/bin/env bash
set -euo pipefail
LLVM23="/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin"
export PATH="$LLVM23:$PATH"
INPUTS="/home/david/buster-fast-bench/agy-6604-m1/wavefront-inputs"
cd ~/buster-fast-bench/agy-6604-m1
clang -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o build/wf_gates
rm -rf zen5-tmp
./build/wf_gates --arch znver5 --inputs "$INPUTS" --clang "$LLVM23/clang" --tmp "$PWD/zen5-tmp" --keep-tmp --only self,tile,ctest,sqlite,lua,skip
