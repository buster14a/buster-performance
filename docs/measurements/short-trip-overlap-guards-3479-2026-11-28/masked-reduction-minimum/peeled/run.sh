#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-3479 EXCLUSIVE_TITLE="Measure the masked reduction cutoff with matched function entry addresses" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3707
sha256sum -c images.sha256
for pad in 0 16 32 48; do
 out=receipts/$pad.tsv
 "$HOME/buster-fast-bench/exclusive.sh" timeout 120 taskset -c 2 "./bench-$pad" "$pad" > "$out.tmp"
 python3 check.py "$out.tmp"
 mv "$out.tmp" "$out"
done
