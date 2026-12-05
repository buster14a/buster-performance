#!/usr/bin/env bash
set -euo pipefail

export PATH="$HOME/.cache/buster/build-tools/cmake-4.4.3-ninja-1.13.2/bin:$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH"
export EXCLUSIVE_OWNER=Codex-3454
export EXCLUSIVE_TITLE='Compare CIE lookup and FDE entry emission'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454#issuecomment-7447039770
lock="$HOME/buster-fast-bench/exclusive.sh"

for variant in "$@"; do
    pushd "$variant" >/dev/null
    "$lock" timeout -k 5 30 clang -O3 -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror -o measure measure.c > build.log 2>&1
    for run in 1 2 3; do
        "$lock" timeout -k 5 35 bash -c '
            cat /proc/loadavg >&2
            ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8 >&2
            taskset -c 2 ./measure
            status=$?
            cat /proc/loadavg >&2
            ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8 >&2
            exit "$status"
        ' > "run$run.csv" 2> "run$run.log"
    done
    popd >/dev/null
done
