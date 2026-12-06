#!/bin/bash
s=$HOME/buster-fast-bench/3743-claude-homes-cost/scripts
c=be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6
$s/profile.sh cand1-cycles cycles:u cand1 tape_cc_census
$s/tree.sh cand1f $c patches/cand1f.patch || exit 1
$s/tree.sh cand2f $c patches/cand2f.patch || exit 1
$s/sweep.sh m4 12 revert main cand1f cand2f
echo m4-done
