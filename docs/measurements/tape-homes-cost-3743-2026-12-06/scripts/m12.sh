#!/bin/bash
s=$HOME/buster-fast-bench/3743-claude-homes-cost/scripts
c=be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6
cd $HOME/buster-fast-bench/3743-claude-homes-cost
while ! grep -q m11-done m11.log; do sleep 10; done
$s/tree.sh cand9 $c patches/cand9.patch || exit 1
$s/sweep.sh m12 12 revert main cand8 cand9
COMPILES=300 $s/profile.sh cand9-cycles cycles:u cand9 tape_cc_census
echo m12-done
