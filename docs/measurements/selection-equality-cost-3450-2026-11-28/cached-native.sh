#!/bin/bash
set -eu -o pipefail
cd "$(dirname "$0")"
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-3450 EXCLUSIVE_TITLE="Measure reuse of classified equality results on recurrent IR and real C" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3712
for outer in 0 1; do
  variants=(base cached)
  if ((outer)); then variants=(cached base); fi
  for corpus in ir c; do
    args=(equal-{1,4,16,64,256}.ir recur.ir)
    need=30
    if [[ $corpus == c ]]; then
      args=(-I../2818/lua-5.4.8/src ../3450/equal-{1,4,16,64,256}.c ../3450/recur.c ../2818/lua-5.4.8/src/lvm.c)
      need=195
    fi
    for side in "${variants[@]}"; do
      out=receipts/$corpus-$outer-$side
      "$lock" timeout 150 taskset -c 2 ./compiler-"$side" benchmark-tier1-select-source "${args[@]}" > "$out.tmp" 2>"$out.log"
      awk -v need="$need" '$1=="matrix"{cnt++; if($7<=0 || $8<=0) bad=1} END{exit (cnt!=need||bad)}' "$out.tmp"
      grep -q 'mismatches=0 uncovered=0' "$out.tmp"
      mv "$out.tmp" "$out.out"
    done
  done
done
