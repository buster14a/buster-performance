#!/bin/bash
# chain-nan2.sh: main at a2136077f (with the tape path's strictness, #3820) and __builtin_isnan merged with it
# (isnan-2.patch): each one's product numbers on sqlite3.c; a hold a step. The count is taken again after every merge
# of main.
cd ~/buster-fast-bench/3743-claude
./lock.sh "build main a2136077f" ./tree4.sh a2136077f > tree-a2136077f.log 2>&1
./lock.sh "product, main a2136077f" ./prod.sh tree-main > prod-a2136077f.log 2>&1
./lock.sh "build a2136077f + __builtin_isnan" ./tree4.sh a2136077f ~/buster-fast-bench/3743-claude/isnan-2.patch > tree-isnan-2.log 2>&1
./lock.sh "product, __builtin_isnan on a2136077f" ./prod.sh tree-main > prod-isnan-2.log 2>&1
echo done > chain-nan2.done
