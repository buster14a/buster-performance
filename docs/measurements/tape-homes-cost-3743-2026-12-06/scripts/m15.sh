#!/bin/bash
s=$HOME/buster-fast-bench/3743-claude-homes-cost/scripts
c=be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6
cd $HOME/buster-fast-bench/3743-claude-homes-cost
$s/tree.sh cand12 $c patches/cand12.patch || exit 1
$s/sweep.sh m15 12 revert main cand11 cand12
$s/profile2.sh c12x cand12 tape_cc_census
echo m15-done
