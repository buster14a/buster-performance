#!/bin/bash
set -eu -o pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-3479 EXCLUSIVE_TITLE="Test length-specialized scalar conversion paths against scalar and current vector code" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3707
sha256sum -c images.sha256
if [[ $# == 0 ]]; then
 "$HOME/buster-fast-bench/exclusive.sh" timeout 100 taskset -c 2 bash native.sh locked
 exit 0
fi
for pad in 0 16 32 48; do
 out=receipts/$pad.tsv
 "./bench-$pad" "$pad" > "$out.tmp"
 awk 'FNR==NR{h[$1]=$2;next} $NF!=h[$3]||$5<=0{bad=1}END{exit bad||FNR!=500}' expected.tsv "$out.tmp"
 mv "$out.tmp" "$out"
done
