#!/bin/bash
D=~/buster-fast-bench/3743-opencode-gbs
cd $D; mkdir -p results
export EXCLUSIVE_OWNER=opencode-fable-3743-research EXCLUSIVE_TITLE="one-thread GB/s research on main 86ddcaf3b" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
X=~/buster-fast-bench/exclusive.sh
while [ ! -f results/q1.done ]; do sleep 5; done
$X ./prof.sh sqlite 300 > results/prof-sqlite.txt 2>&1
$X ./prof.sh rad 40 > results/prof-rad.txt 2>&1
$X ./prof.sh lua 100 > results/prof-lua.txt 2>&1
$X ./prof.sh muslw 4 > results/prof-muslw.txt 2>&1
./ladder.sh
echo Q2-DONE > results/q2.done
