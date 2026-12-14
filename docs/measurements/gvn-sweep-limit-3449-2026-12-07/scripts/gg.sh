#!/bin/bash
# gg.sh: build main 416ec6ff1 with the rounds gate (gvn-gate.patch), then run it three times, each under the lock on CPU 2.
set -uo pipefail
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
sed -e 's/claude-fable-3429/claude-fable-3449/' -e "s/assembler layout relaxation/GVN sort route/" -e 's#issues/3429#issues/3449#' mkn.sh > mkg.sh && chmod +x mkg.sh
[ -x compiler-gg ] || ./mkg.sh gg 416ec6ff183833f5f9071e668ed7f974cbc7e3b7 gvn-gate.patch
[ "$(cat mk-gg.status)" = ok ] || { echo "build failed" > gg.done; exit 1; }
export EXCLUSIVE_OWNER=claude-fable-3449 EXCLUSIVE_TITLE='GVN sort route' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449
mkdir -p gg
for round in 1 2 3; do
    ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-gg test-ir-gvn --gate-rounds > gg/round-$round.txt 2> gg/round-$round.err
    echo "round $round: $?" >> gg/status
done
echo done > gg.done
