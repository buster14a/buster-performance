#!/bin/bash
D=$HOME/buster-fast-bench/5991-claude; cd $D
export EXCLUSIVE_OWNER=claude-5991 EXCLUSIVE_TITLE="Linker: the last steps of the regression since #4871 (#5991)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5991
grep -P "^f\w+_1t\t" lists/hello_pie.h6.list > lists/hello_pie.h7.list; grep -P "^f\w+_mt\t" lists/hello_pie.h6.list > lists/hello_pie.h8.list; cp lists/hello_pie.h7.list lists/hello_pie.h9.list
wc -l lists/hello_pie.h[789].list
for h in 7 8 9; do ~/buster-fast-bench/exclusive.sh timeout -k 5 115 scripts/hold6.sh hello_pie $h warm 1500 4 85 > logs/9.$h.log 2>&1; echo "h$h $?"; sleep 2; done
echo finished
