#!/usr/bin/env bash
set -euo pipefail
W=$HOME/buster-fast-bench/5298-deepseek
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
T=$1
cd "$W/$T"
mkdir -p "$W/bin/$T"
F="-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror"
$CLANG $F -Isrc tools/wavefront/wf_driver.c -o "$W/bin/$T/buster-wf" -lm &
$CLANG -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o "$W/bin/$T/wf_gates" &
wait
ls -la "$W/bin/$T" | grep -v '\.o$'
