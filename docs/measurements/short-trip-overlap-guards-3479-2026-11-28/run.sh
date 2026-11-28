#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-3479 EXCLUSIVE_TITLE="Check the short and full array-loop suites after simplifying the alias guard" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3707
mkdir -p receipts
sha256sum -c images.sha256
for arch in znver5 x86-64; do
 for prog in short harness; do
  args=(all); count=625
  if [[ $prog == harness ]]; then args+=(0); count=25; fi
  for side in clang distance scalar baseline hybrid; do
   out=receipts/$prog-$side-$arch.tsv
   if [[ ! -s $out ]]; then
    "$lock" timeout 150 taskset -c 2 "./$prog-$side-$arch" "${args[@]}" > "$out.tmp"
    test "$(wc -l < "$out.tmp")" -eq "$count"
    mv "$out.tmp" "$out"
   fi
   diff <(awk '{print $1,$2,$NF}' "receipts/$prog-clang-$arch.tsv") <(awk '{print $1,$2,$NF}' "$out")
  done
 done
done
