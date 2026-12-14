#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#4388: builds one side's eight checker placements (znver5 Release, no debug information), baked, on the 9700X:
#   buildside.sh SIDE   (trees/SIDE, a source tree of 416ec6ff, with fix.patch applied for the fix side)
set -euo pipefail
dir=$HOME/buster-fast-bench/4388-claude
side=$1
cd "$dir/trees/$side"
export BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0
./build.sh shifts --checker-placements --config Release --jobs 16 build/placements main_unit_checker.c 0 16 32 48 2048 2064 2080 2096
for p in 0 16 32 48 2048 2064 2080 2096; do
    printf '%s\t%s\t%s\n' "$side" "$p" "$(sha256sum < build/placements/compiler-$p | cut -d' ' -f1)"
done > "$dir/results/placements-$side.tsv"
nm build/placements/compiler-0 | grep -E "lane_exit_(look_at|refusal_note)" > "$dir/results/symbols-$side.txt" || true
echo done > "$dir/results/build-$side.done"
