#!/bin/bash
s=$HOME/buster-fast-bench/3743-claude-homes-cost/scripts
c=be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6
cd $HOME/buster-fast-bench/3743-claude-homes-cost
for k in k1 k2 k3; do $s/tree.sh $k $c patches/$k.patch || exit 1; done
$s/sweep.sh m10 8 revert nohomes k1 k2 k3
echo m10-done
