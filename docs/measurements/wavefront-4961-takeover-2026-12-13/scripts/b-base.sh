#!/usr/bin/env bash
set -euo pipefail
D=$HOME/buster-fast-bench/wf-4961-claude
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
$CC -O2 -Wall -Wextra -Werror $D/t-h1/tools/wavefront/wf_bench.c -o $D/bin/wf_bench -lm
for t in m0 h1; do for p in 0 1040 2096; do echo "$t p$p: $($D/build-cc.sh $D/t-$t $D/bin/$t-p$p $p)"; done; done
