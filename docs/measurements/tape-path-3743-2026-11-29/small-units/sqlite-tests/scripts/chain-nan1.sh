#!/bin/bash
# chain-nan1.sh: main at cde94d260 and __builtin_isnan in the tape path on it (isnan-1.patch): each one's product
# numbers on sqlite3.c; a hold a step.
cd ~/buster-fast-bench/3743-claude
./lock.sh "build main cde94d260" ./tree4.sh cde94d260 > tree-cde94d260.log 2>&1
./lock.sh "product, main cde94d260" ./prod.sh tree-main > prod-cde94d260.log 2>&1
./lock.sh "build cde94d260 + __builtin_isnan" ./tree4.sh cde94d260 ~/buster-fast-bench/3743-claude/isnan-1.patch > tree-isnan-1.log 2>&1
./lock.sh "product, __builtin_isnan" ./prod.sh tree-main > prod-isnan-1.log 2>&1
echo done > chain-nan1.done
