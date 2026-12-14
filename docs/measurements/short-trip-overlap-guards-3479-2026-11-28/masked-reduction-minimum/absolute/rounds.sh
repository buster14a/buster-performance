#!/bin/bash
set -euo pipefail
mkdir -p receipts
for pad in 0 16 32 48; do
 for round in 0 1 2 3 4 5 6 7; do
  sides=(group early)
  if (((round+pad/16)%2)); then sides=(early group); fi
  for k in max_i32 count_eq_u8; do
   for side in "${sides[@]}"; do
    "./$side-$pad" "$k" > "receipts/$pad-$round-$k-$side.tsv"
   done
  done
 done
done
