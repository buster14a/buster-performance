#!/bin/bash
D=$HOME/buster-fast-bench/5955-claude; cd $D
export EXCLUSIVE_OWNER=claude-5955 EXCLUSIVE_TITLE="Linker: recover the regression since #4871 (#5955)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5955
X=~/buster-fast-bench/exclusive.sh
for h in 1 2; do for b in old base head; do cp --reflink=never bin/$b bin/$b$h; done; done; sha256sum bin/* > results/bin4.sha256
rm -f lists/*; python3 scripts/lists2.py $D buster-link-command.txt
while read -r i h r p; do $X timeout -k 5 115 scripts/hold4.sh $i $h warm $r $p 95 > logs/4.$i.$h.log 2>&1; echo "$i $h $?"; sleep 2; done < queue/q4

echo finished
