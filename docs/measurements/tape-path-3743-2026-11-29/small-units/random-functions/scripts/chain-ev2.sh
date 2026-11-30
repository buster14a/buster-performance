#!/bin/bash
# chain-ev2.sh: main at 8e0adc054 (with buster#3822) and the evictions' fix merged with it (evict-1.patch applies to
# it unchanged): each one's product numbers on sqlite3.c; a hold a step. The count is taken again after every merge
# of main (../long-double/README.md).
cd ~/buster-fast-bench/3743-claude
./lock.sh "build main 8e0adc054" ./tree4.sh 8e0adc054 > tree-8e0adc054.log 2>&1
./lock.sh "product, main 8e0adc054" ./prod.sh tree-main > prod-8e0adc054.log 2>&1
./lock.sh "build 8e0adc054 + the evictions" ./tree4.sh 8e0adc054 ~/buster-fast-bench/3743-claude/evict-1.patch > tree-evict-2.log 2>&1
./lock.sh "product, the evictions on 8e0adc054" ./prod.sh tree-main > prod-evict-2.log 2>&1
echo done > chain-ev2.done
