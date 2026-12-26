#!/bin/bash
set -euo pipefail
cd /home/david/dev/buster-dot-6475
export PATH="$PWD/build/dot-lld-path:$HOME/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin:$PATH"
export BUSTER_SWEEP_BASE=8f539451917ea56c19af1570bfd5814344c2f6c4
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -lm -o build/wf_bench-integrated
build/wf_bench-integrated --sweep build "$PWD/build/sweep-integrated-cc" "$PWD/build/wf-inputs" 73451f8b26182a60526b124ffa5b220836ba4401 >build/dot-integrated-cc-build.log 2>&1
build/wf_bench-integrated --sweep send "$PWD/build/sweep-integrated-cc" dot-6475-integrated-cc 'Wide correctness #6475 integrated (0C)' https://github.com/buster14a/buster/pull/6522 >build/dot-integrated-cc-send.log 2>&1 &
cc=$!
BUSTER_SWEEP_DRIVER=buster-wf-opt build/wf_bench-integrated --sweep build "$PWD/build/sweep-integrated-opt" "$PWD/build/wf-inputs" 73451f8b26182a60526b124ffa5b220836ba4401 >build/dot-integrated-opt-build.log 2>&1
build/wf_bench-integrated --sweep send "$PWD/build/sweep-integrated-opt" dot-6475-integrated-opt 'Wide correctness #6475 integrated (O2)' https://github.com/buster14a/buster/pull/6522 >build/dot-integrated-opt-send.log 2>&1 &
opt=$!
wait "$cc"
wait "$opt"
