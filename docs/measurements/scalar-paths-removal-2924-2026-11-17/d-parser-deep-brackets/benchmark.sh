#!/bin/bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
clang_path=$(find "$HOME/.cache/buster/benchpress-clang" -name clang -type l -print -quit)
export EXCLUSIVE_OWNER=codex-3442 EXCLUSIVE_TITLE='Compare K1 deep bracket enclosure'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3442
lock="$HOME/buster-fast-bench/exclusive.sh"
"$clang_path" --version
"$lock" timeout -k 5 45 "$clang_path" -O3 -march=znver5 -Wall -Wextra -Werror compare.c -o compare
"$lock" timeout -k 5 120 taskset -c 2 ./compare > native.csv
wc -l native.csv
