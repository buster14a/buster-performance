#!/bin/bash
s=$HOME/buster-fast-bench/3743-claude-homes-cost/scripts
$s/tree.sh cand1 be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6 patches/cand1.patch || exit 1
$s/sweep.sh m3 12 revert main cand1 nohomes
echo m3-done
