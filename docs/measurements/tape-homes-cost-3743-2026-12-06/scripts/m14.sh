#!/bin/bash
s=$HOME/buster-fast-bench/3743-claude-homes-cost/scripts
c=be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6
cd $HOME/buster-fast-bench/3743-claude-homes-cost
$s/tree.sh cand11 $c patches/cand11.patch || exit 1
$s/sweep.sh m14 12 revert main cand10 cand11
$s/profile2.sh c11x cand11 tape_cc_census
echo m14-done
