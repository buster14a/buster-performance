#!/bin/bash
D=$HOME/buster-fast-bench/5955-claude; cd $D
export EXCLUSIVE_OWNER=claude-5955 EXCLUSIVE_TITLE="Linker: recover the regression since #4871 (#5955)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5955
X=~/buster-fast-bench/exclusive.sh
for i in buster_self raddbg; do cp lists/$i.h1.list lists/$i.h9.list; done
python3 scripts/lists3.py $D buster-link-command.txt
$X timeout -k 5 110 scripts/perf3.sh > logs/perf3.log 2>&1; echo "perf $?"
while read -r i r p; do $X timeout -k 5 115 scripts/hold3.sh $i 3 warm $r $p 95 > logs/3.$i.log 2>&1; echo "$i $?"; sleep 2; done < queue/q3
echo finished
