#!/bin/bash
# gh2.sh: six more alternating rounds of the change's and main's gate builds, each under the lock on CPU 2: the first
# three rounds' smallest cells were bimodal by process in the change's build.
set -uo pipefail
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3449 EXCLUSIVE_TITLE='GVN sort route' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449
mkdir -p gh2
for round in 4 5 6 7 8 9; do
    ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-gg test-ir-gvn --gate-rounds > gh2/main-round-$round.txt 2> gh2/main-round-$round.err
    echo "main round $round: $?" >> gh2/status
    ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-gh test-ir-gvn --gate-rounds > gh2/round-$round.txt 2> gh2/round-$round.err
    echo "round $round: $?" >> gh2/status
done
echo done > gh2.done
