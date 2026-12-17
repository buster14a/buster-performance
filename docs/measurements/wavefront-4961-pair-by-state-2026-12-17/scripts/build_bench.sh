#!/usr/bin/env bash
# The new wf_bench (this branch) and main's, with the flags #5212's record used.
set -euo pipefail
DIR=~/buster-fast-bench/5266-claude
CLANG=/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
mkdir -p "$DIR/bin"
"$CLANG" -O2 -Wall -Wextra -Werror "$DIR/wfb_src/wf_bench.c" -o "$DIR/bin/wf_bench"
"$CLANG" -O2 -Wall -Wextra -Werror "$DIR/wfb_src/wf_bench_main.c" -o "$DIR/bin/wf_bench_main"
"$DIR/bin/wf_bench" --self-test
sha256sum "$DIR/wfb_src/"*.c "$DIR/bin/"*
echo "build exit 0"
