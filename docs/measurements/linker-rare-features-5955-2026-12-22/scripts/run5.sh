#!/bin/bash
D=$HOME/buster-fast-bench/5955-claude; cd $D
export EXCLUSIVE_OWNER=claude-5955 EXCLUSIVE_TITLE="Linker: recover the regression since #4871 (#5955)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5955
python3 scripts/lists5.py $D buster-link-command.txt
for i in sqlite_g sqlite_o hello_pie raddbg; do ~/buster-fast-bench/exclusive.sh timeout -k 5 115 scripts/hold5.sh $i 5 warm 700 8 85 > logs/5.$i.log 2>&1; echo "$i $?"; sleep 2; done
echo finished
