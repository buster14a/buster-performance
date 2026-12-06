#!/bin/bash
s=$HOME/buster-fast-bench/3743-claude-homes-cost/scripts
c=be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6
cd $HOME/buster-fast-bench/3743-claude-homes-cost
$s/tree.sh cand10 $c patches/cand10.patch || exit 1
$s/sweep.sh m13 12 revert main cand9 cand10
$s/profile2.sh c10x cand10 tape_cc_census
$s/profile2.sh c10scan cand10 tape_cc_scan
$s/profile4.sh c10s cand10
echo m13-done
