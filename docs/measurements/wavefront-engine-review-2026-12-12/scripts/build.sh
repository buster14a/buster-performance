#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/wf-review-claude"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
cd "$BASE/src-20e433ba"
"$CLANG" --version | head -1
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc tools/wavefront/wf_driver.c -lm -o "$BASE/bin/buster-wf"
sha256sum "$BASE/bin/buster-wf"
size -A "$BASE/bin/buster-wf" | grep -E "text|rodata|bss|data" 
echo BUILD_DONE
