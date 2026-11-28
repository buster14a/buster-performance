#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-2829 EXCLUSIVE_TITLE="Qualify packed read-modify-write selection across the array kernels" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3645
lock=$HOME/buster-fast-bench/exclusive.sh
sha256sum -c images.sha256
for pad in 0 16 32 48; do
 arches=(znver5 x86-64); if (((pad/16)%2)); then arches=(x86-64 znver5); fi
 for arch in "${arches[@]}"; do
  out=receipts/$arch-$pad.tsv
  "$lock" timeout 180 taskset -c 2 "./bench-$arch-$pad" "$pad" > "$out.tmp"
  awk 'FNR==NR{h[$1]=$NF;next} $NF!=h[$3] || $7==0 || $8==0{bad=1} END{exit (bad || FNR!=300)}' "reference-$arch.tsv" "$out.tmp"
  mv "$out.tmp" "$out"
 done
done
