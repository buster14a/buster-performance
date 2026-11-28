#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-2755 EXCLUSIVE_TITLE="Compare the conversion loop's unroll and memory-operand costs at matched addresses" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2755
lock=$HOME/buster-fast-bench/exclusive.sh
sha256sum -c images.sha256
for pad in 0 16 32 48; do
 "$lock" timeout 90 taskset -c 2 "./bench-$pad" "$pad" > "receipts/$pad.tsv.tmp"
 test "$(wc -l < "receipts/$pad.tsv.tmp")" -eq 24
 awk 'NR==1 {h=$NF} $NF!=h||$6==0||$7==0{exit 1}' "receipts/$pad.tsv.tmp"
 mv "receipts/$pad.tsv.tmp" "receipts/$pad.tsv"
done
