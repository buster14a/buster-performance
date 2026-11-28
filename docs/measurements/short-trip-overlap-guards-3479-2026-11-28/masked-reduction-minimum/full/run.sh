#!/bin/bash
set -eu -o pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-3479 EXCLUSIVE_TITLE="Qualify all short and 8 KB kernels after tuning two masked reduction thresholds" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3707
mkdir -p receipts
sha256sum -c images.sha256
for arch in x86-64 znver5; do
 for prog in short harness; do
  args=(all); count=625
  if [[ $prog == harness ]]; then args+=(0); count=25; fi
  out=receipts/$prog-group-$arch.tsv
  "$HOME/buster-fast-bench/exclusive.sh" timeout 150 taskset -c 2 "./$prog-$arch" "${args[@]}" > "$out.tmp"
  test "$(wc -l < "$out.tmp")" -eq "$count"
  mv "$out.tmp" "$out"
 done
done
