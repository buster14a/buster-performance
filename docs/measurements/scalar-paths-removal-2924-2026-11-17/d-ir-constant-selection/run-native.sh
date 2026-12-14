#!/bin/bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
clang_path=$(find "$HOME/.cache/buster/benchpress-clang" -name clang -type l -print -quit)
export EXCLUSIVE_OWNER=codex-3445 EXCLUSIVE_TITLE='Measure IR constant select by vector and lane width'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3445
exclusive="$HOME/buster-fast-bench/exclusive.sh"
"$clang_path" --version
"$exclusive" timeout -k 5 45 "$clang_path" -O3 -march=znver5 -Wall -Wextra -Werror select-bench.c -o select-bench
objdump --disassemble=prior_select select-bench > prior-select.asm
objdump --disassemble=packed_select select-bench > packed-select.asm
"$exclusive" timeout -k 5 45 taskset -c 2 bash -c '
    set -e
    cat /proc/loadavg
    ./select-bench > rounds.csv
    cat /proc/loadavg'
