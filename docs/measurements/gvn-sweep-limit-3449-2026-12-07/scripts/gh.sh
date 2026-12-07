#!/bin/bash
# gh.sh: build main 416ec6ff1 with the change and the same gate (gvn-change-gate.patch: one grouping, so its three
# columns are three turns of the same code), then run it three times, each under the lock on CPU 2.
set -uo pipefail
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
[ -x compiler-gh ] || ./mkg.sh gh 416ec6ff183833f5f9071e668ed7f974cbc7e3b7 gvn-change-gate.patch
[ "$(cat mk-gh.status)" = ok ] || { echo "build failed" > gh.done; exit 1; }
export EXCLUSIVE_OWNER=claude-fable-3449 EXCLUSIVE_TITLE='GVN sort route' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449
mkdir -p gh
for round in 1 2 3; do
    ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-gh test-ir-gvn --gate-rounds > gh/round-$round.txt 2> gh/round-$round.err
    echo "round $round: $?" >> gh/status
    ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-gg test-ir-gvn --gate-rounds > gh/main-round-$round.txt 2> gh/main-round-$round.err
    echo "main round $round: $?" >> gh/status
done
~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-gh test-ir-gvn > gh/test-ir-gvn.txt 2>&1; echo "test-ir-gvn: $?" >> gh/status
echo done > gh.done
