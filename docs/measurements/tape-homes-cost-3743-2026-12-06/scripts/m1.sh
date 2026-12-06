#!/bin/bash
# m1: the trees of the first sweep: main before homes, main, main without the census, main with the census only; a
# profile of main; the sweep.
cd ~/buster-fast-bench/3743-claude-homes-cost
s=scripts
$s/tree.sh pre 591953a4e7c971b61e87f0a930bd972dced2db94
$s/tree.sh main be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6
$s/tree.sh nohomes be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6 patches/nohomes.patch || exit 1
$s/tree.sh censusonly be14f9c5fdc4e35a805c28a1df5d0247c2b3b0f6 patches/censusonly.patch || exit 1
$s/profile.sh main-cycles cycles:u main tape_cc_census
$s/profile.sh main-instructions instructions:u main tape_cc_census
$s/sweep.sh m1 15 pre main nohomes censusonly
echo m1-done
