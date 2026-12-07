#!/bin/bash
# q6 and q7 again with the entered headers taken from -MD's rule (-E's markers name only the files that give tokens).
D=~/buster-fast-bench/3743-opencode-gbs
cd $D
export EXCLUSIVE_OWNER=opencode-fable-3743-research EXCLUSIVE_TITLE="one-thread GB/s research: header and start ceilings" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
X=~/buster-fast-bench/exclusive.sh
T=/dev/shm/opencode-gbs; B=$D/buster/build/compiler
rm -rf $T/copy $T/shadow results/stat-*-copy.txt results/stat-*-shadow.txt results/tokens-shadow.txt results/q8.done
for n in lua muslw sqlite rad; do
    $X python3 shadow.py $n lists/$n-prelude.list $B $T/copy $T/shadow
done > results/shadow.txt 2>&1
runs() { case $1 in muslw*) echo 5;; *) echo 20;; esac; }
for n in lua muslw sqlite rad; do
    for arm in copy shadow; do $X ./stat.sh $n-$arm $(runs $n) bails > results/stat-$n-$arm.txt 2>&1; done
done
for n in lua-copy lua-shadow muslw-copy muslw-shadow sqlite-copy sqlite-shadow rad-copy rad-shadow; do $X python3 tokens.py lists/$n.list $B; done > results/tokens-shadow.txt 2>&1
echo Q8-DONE > results/q8.done
