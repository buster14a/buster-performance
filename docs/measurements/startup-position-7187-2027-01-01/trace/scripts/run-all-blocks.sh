#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Orchestrate 12 balanced 6-round blocks (24 matched F/B/L rounds per pad across pads 0, 3168, 3696)
# plus 1 host-disasm collection hold. Each hold is separate (~20-26s, timeout <110s) under exclusive.sh.
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000
test -z "${BUSTER_9700X_HELD:-}"

bash hold host-info bash collect-host-info.sh
test "$(tail -1 holds/host-info.log)" = exit=0
echo "DONE host-info"

orders=(FBL FLB BFL BLF LFB LBF)
pads=(0 3168 3696)

# 4 waves x 3 pads = 12 blocks; each block = 6 rounds (all 6 orders once), copy_idx=(j+w)%4
# Across the 4 waves of each pad, every (order, copy_idx) cell (6 x 4 = 24) occurs exactly once!
for w in 0 1 2 3; do
    for pad in "${pads[@]}"; do
        bid=$(printf 'p%d_w%d' "$pad" "$w")
        specs=()
        for j in 0 1 2 3 4 5; do
            r=$(( w * 6 + j ))
            cidx=$(( (j + w) % 4 ))
            specs+=( "${r}:${orders[$j]}:${cidx}" )
        done
        bash hold "$bid" bash trace-block.sh "$bid" "$pad" "${specs[@]}"
        test "$(tail -1 "holds/$bid.log")" = exit=0
        echo "DONE $bid"
    done
done
echo "ALL_12_BLOCKS_DONE"
