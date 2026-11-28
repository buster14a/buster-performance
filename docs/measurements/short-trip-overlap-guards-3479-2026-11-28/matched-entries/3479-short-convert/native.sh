#!/bin/bash
set -eu -o pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-3479 EXCLUSIVE_TITLE="Isolate the conversion loop entry and scalar tail at matching addresses" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3707
sha256sum -c images.sha256
for pad in 0 16 32 48; do
 out=receipts/$pad.tsv
 "$HOME/buster-fast-bench/exclusive.sh" timeout 60 taskset -c 2 "./bench-$pad" "$pad" > "$out.tmp"
 awk 'FNR==NR{h[$1]=$2;next} $NF!=h[$3]||$5<=0{bad=1}END{exit bad||FNR!=500}' expected.tsv "$out.tmp"
 mv "$out.tmp" "$out"
done
