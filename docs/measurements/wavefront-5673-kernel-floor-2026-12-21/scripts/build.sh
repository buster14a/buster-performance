#!/usr/bin/env bash
# Build the measured binaries from $W/buster with CI's clang (run under the lock).
set -euo pipefail
W=$HOME/buster-fast-bench/5673-claude
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
cd "$W/buster"
mkdir -p "$W/bin"
F="-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror"
$CLANG $F -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o "$W/bin/buster-wf-cc" &
$CLANG $F -Isrc tools/wavefront/wf_driver.c -o "$W/bin/buster-wf" -lm &
$CLANG -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o "$W/bin/wf_bench" -lm &
wait
ls -la "$W/bin"; sha256sum "$W/bin"/*
