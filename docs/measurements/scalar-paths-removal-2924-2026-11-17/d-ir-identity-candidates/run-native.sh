#!/bin/bash
set -eu
cd "$HOME/buster-fast-bench/2924-codex-6b0d3532/identity"
clang_path=$(find "$HOME/.cache/buster/benchpress-clang" -name clang -type l -print -quit)
export EXCLUSIVE_OWNER=codex-3445 EXCLUSIVE_TITLE='IR identity candidate packets'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3445
exclusive=$HOME/buster-fast-bench/exclusive.sh
"$exclusive" timeout -k 5 60 "$clang_path" -O3 -march=znver5 -Wall -Wextra -Werror identity-bench.c -o identity-bench
"$exclusive" timeout -k 5 120 taskset -c 2 bash -c 'ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; ./identity-bench > rounds.csv; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head'
