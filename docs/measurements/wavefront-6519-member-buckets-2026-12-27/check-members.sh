#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -eu
mapfile -d '' -t zen <zen5
for arm in of cf; do
    compact=0
    if [[ $arm = cf ]]; then compact=1; fi
    clang "${zen[@]}" -gline-tables-only -fno-omit-frame-pointer -O0 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-strict-aliasing -DBUSTER_COMPACT="$compact" -Isrc/"$arm"/src -I"$ROOT/src" "$REC/members.c" -lm -o "bin/test-$arm"
    for mode in small medium; do
        echo "$arm $mode"
        ASAN_OPTIONS=detect_leaks=1 timeout 30 "bin/test-$arm" "$mode"
    done
done
