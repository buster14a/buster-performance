#!/usr/bin/env bash
# usage: build.sh TREE OUTDIR [extra clang flags...]  (production driver, instrumented driver, gates)
set -euo pipefail
tree="$1"; out="$2"; shift 2
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
mkdir -p "$out"
cd "$tree"
$CC -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Isrc "$@" tools/wavefront/wf_cc.c -o "$out/buster-wf-cc"
$CC -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc "$@" tools/wavefront/wf_driver.c -o "$out/buster-wf" -lm
$CC -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o "$out/wf_gates"
$CC -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o "$out/wf_bench" -lm
sha256sum "$out"/buster-wf-cc "$out"/buster-wf | cut -c1-16
