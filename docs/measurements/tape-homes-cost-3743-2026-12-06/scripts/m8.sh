#!/bin/bash
s=$HOME/buster-fast-bench/3743-claude-homes-cost/scripts
c=be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6
while ! grep -q m7-done m7.log; do sleep 10; done
$s/tree.sh cand4 $c patches/cand4.patch || exit 1
$s/sweep.sh m8 12 revert main cand3 cand4
$s/profile.sh cand4-cycles cycles:u cand4 tape_cc_census
echo m8-done
