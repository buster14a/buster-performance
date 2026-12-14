#!/bin/bash
s=$HOME/buster-fast-bench/3743-claude-homes-cost/scripts
c=be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6
while ! grep -q m8-done m8.log; do sleep 10; done
$s/tree.sh cand6 $c patches/cand6.patch || exit 1
$s/sweep.sh m9 12 revert main cand4 cand6
$s/profile.sh cand6-cycles cycles:u cand6 tape_cc_census
echo m9-done
