#!/bin/bash
# The queue: each line one hold of the 9700X's lock.
D=~/buster-fast-bench/3743-opencode-gbs
cd $D; mkdir -p results
export EXCLUSIVE_OWNER=opencode-fable-3743-research EXCLUSIVE_TITLE="one-thread GB/s research on main 86ddcaf3b" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
X=~/buster-fast-bench/exclusive.sh
$X ./stat.sh sqlite 20 bails > results/stat-sqlite.txt 2>&1
$X ./stat.sh rad 10 bails > results/stat-rad.txt 2>&1
$X ./stat.sh lua 20 bails > results/stat-lua.txt 2>&1
$X ./stat.sh musl 5 bails > results/stat-musl.txt 2>&1
$X ./stat.sh muslw 5 bails > results/stat-muslw.txt 2>&1
for l in sqlite rad lua muslw; do $X python3 tokens.py lists/$l.list $D/buster/build/compiler; done > results/tokens.txt 2>&1
echo Q1-DONE > results/q1.done
