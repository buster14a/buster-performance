#!/bin/bash
set -euo pipefail
clang="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
"$clang" --version
sha256sum measure.c kernels.inc
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -15 || true
cat /proc/loadavg
"$clang" -Wall -Wextra -Werror -O3 -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing measure.c -o measure
taskset -c 2 ./measure > runs.csv
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -15 || true
cat /proc/loadavg
wc -l runs.csv
