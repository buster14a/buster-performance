#!/bin/bash
s=$HOME/buster-fast-bench/3743-claude-homes-cost/scripts
c=be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6
while ! grep -q m5-done m5.log; do sleep 10; done
$s/tree.sh cand3 $c patches/cand3.patch || exit 1
$s/sweep.sh m6 12 revert main cand1f cand3
$s/profile.sh cand3-cycles cycles:u cand3 tape_cc_census
echo m6-done
