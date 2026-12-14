#!/bin/bash
s=$HOME/buster-fast-bench/3743-claude-homes-cost/scripts
c=be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6
cd $HOME/buster-fast-bench/3743-claude-homes-cost
while ! grep -q m10-done m10.log; do sleep 10; done
$s/tree.sh cand8 $c patches/cand8.patch || exit 1
$s/sweep.sh m11 12 revert main cand6 cand8
COMPILES=300 $s/profile.sh cand8-cycles cycles:u cand8 tape_cc_census
echo m11-done
