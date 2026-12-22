#!/bin/bash
D=$HOME/buster-fast-bench/5991-claude; cd $D
export EXCLUSIVE_OWNER=claude-5991 EXCLUSIVE_TITLE="Linker: the last steps of the regression since #4871 (#5991)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5991
X=~/buster-fast-bench/exclusive.sh
mv results/gate results/gate.superseded3; mv results/phases6 results/phases6.superseded3; cp --reflink=never bin/old bin/old6
python3 scripts/lists6.py $D buster-link-command.txt
OUT=phases8 $X timeout -k 5 115 scripts/phases2.sh > logs/phases8.log 2>&1; echo "phases8 $?"; sleep 2
for i in buster_self hello_pie hello_static sqlite_o sqlite_g raddbg synth_o synth_g synthcpp_o synthcpp_g; do $X timeout -k 5 115 scripts/hold6.sh $i 6 warm 700 8 85 > logs/6.$i.log 2>&1; echo "$i $?"; sleep 2; done
echo finished
