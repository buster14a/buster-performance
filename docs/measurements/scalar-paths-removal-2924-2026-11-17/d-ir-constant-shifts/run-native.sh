#!/bin/bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
clang_path=$(find "$HOME/.cache/buster/benchpress-clang" -name clang -type l -print -quit)
export EXCLUSIVE_OWNER=codex-3445 EXCLUSIVE_TITLE='Measure IR packed constant shifts by vector and lane width'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3445
exclusive="$HOME/buster-fast-bench/exclusive.sh"
"$clang_path" --version
"$exclusive" timeout -k 5 45 "$clang_path" -O3 -march=znver5 -Wall -Wextra -Werror shift-bench.c -o shift-bench
objdump --disassemble=prior_shift shift-bench > prior-shift.asm
objdump --disassemble=packed_shift shift-bench > packed-shift.asm
"$exclusive" timeout -k 5 45 taskset -c 2 bash -c '
    set -e
    cat /proc/loadavg
    ./shift-bench > rounds.csv
    cat /proc/loadavg'
