#!/usr/bin/env bash
# mkfinal.sh TREE PREFIX: the driver from TREE at four placements of its hot sections (BUSTER_WF_HOT_PAD_BYTES 0, 16, 32, 48),
# as cc-PREFIX00 ... cc-PREFIX48, built at once. One lock hold.
set -euo pipefail
cd ~/buster-fast-bench/5704-claude
for n in 00 16 32 48; do ./build.sh "$2$n" "$1" -DBUSTER_WF_HOT_PAD_BYTES=$((10#$n)) > "build.$2$n.log" 2>&1 & done
wait
cat build."$2"??.log | grep -E "exit|cc-"
[ "$(cat build."$2"??.log | grep -c 'exit 0')" = 4 ]
