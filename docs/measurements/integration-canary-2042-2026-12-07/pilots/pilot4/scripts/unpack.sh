#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Unpacks the off-host payload on benchpress (under the lock: decompression is CPU work) and checks each source
# tree's Git tree identity: trees/SIDE from `git archive`, the unbaked placements beside build/placements/.
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
cd "$root"
zstd -dq --long=27 -c incoming/payload.tar.zst | tar xf - -C incoming
for side in base candidate slowdown; do
    tar xf "incoming/ship/tree-$side.tar"
    mkdir -p "trees/$side/build/placements"
    for f in "incoming/$side"/compiler-*; do mv -- "$f" "trees/$side/build/placements/$(basename "$f").unbaked"; done
    tree=$(cd "trees/$side" && git init -q . && git add -A && git write-tree)
    rm -rf "trees/$side/.git"
    printf '%s\t%s\n' "$side" "$tree"
done
rm -rf incoming/ship incoming/base incoming/candidate incoming/slowdown
