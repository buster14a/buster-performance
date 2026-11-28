#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-3450 EXCLUSIVE_TITLE="Measure checked floating-select IR, recurrent selects and C controls by function" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3712
mkdir -p receipts
sha256sum -c images.sha256
for outer in 0 1 2; do
  orders=(base draft straight)
  if [[ $outer == 1 ]]; then orders=(straight draft base); elif [[ $outer == 2 ]]; then orders=(draft base straight); fi
  for side in "${orders[@]}"; do
    out=receipts/ir-$outer-$side
    "$lock" timeout 100 taskset -c 2 "./compiler-$side" benchmark-tier1-select-source equal-{1,4,16,64,256}.ir recur.ir > "$out.tmp" 2> "$out.log"
    awk '$1=="matrix"{count++; if ($7<=0 || $8<=0) bad=1} END{exit (bad || count!=30)}' "$out.tmp"
    grep -q 'mismatches=0 uncovered=0' "$out.tmp"
    mv "$out.tmp" "$out.out"
  done
  if [[ $outer != 2 ]]; then
    for side in "${orders[@]}"; do
      out=receipts/c-$outer-$side
      "$lock" timeout 120 taskset -c 2 "./compiler-$side" benchmark-tier1-select-source -I../2818/lua-5.4.8/src ../3450/equal-{1,4,16,64,256}.c ../3450/recur.c ../2818/lua-5.4.8/src/lvm.c > "$out.tmp" 2> "$out.log"
      awk '$1=="matrix"{count++; if ($7<=0 || $8<=0) bad=1} END{exit (bad || count<40)}' "$out.tmp"
      grep -q 'mismatches=0 uncovered=0' "$out.tmp"
      mv "$out.tmp" "$out.out"
    done
  fi
done
