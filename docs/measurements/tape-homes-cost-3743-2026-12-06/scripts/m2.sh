#!/bin/bash
# m2: what the homes cost where they merged (bd9bf13a against its parent, pre) and on main (main against main with
# the homes' merge reverted), with main without the census, in one sweep.
cd ~/buster-fast-bench/3743-claude-homes-cost
s=scripts
$s/tree.sh homes bd9bf13a956fb795a239b51a0bb21872d6cc85dc || exit 1
$s/tree.sh revert be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6 patches/revert-homes.patch || exit 1
$s/sweep.sh m2 15 pre homes revert main nohomes
echo m2-done
