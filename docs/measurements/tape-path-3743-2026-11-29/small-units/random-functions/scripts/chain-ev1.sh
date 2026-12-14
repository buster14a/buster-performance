#!/bin/bash
# chain-ev1.sh: buster#3821's head (f8754b8dd: main at c4b00fb24 with the statement expression's spill) and the
# fixed registers' evictions on it (evict-1.patch): each one's product numbers on sqlite3.c; a hold a step.
cd ~/buster-fast-bench/3743-claude
./lock.sh "build #3821's head f8754b8dd" ./tree4.sh f8754b8dd > tree-f8754b8dd.log 2>&1
./lock.sh "product, f8754b8dd" ./prod.sh tree-main > prod-f8754b8dd.log 2>&1
./lock.sh "build f8754b8dd + the evictions" ./tree4.sh f8754b8dd ~/buster-fast-bench/3743-claude/evict-1.patch > tree-evict-1.log 2>&1
./lock.sh "product, the evictions" ./prod.sh tree-main > prod-evict-1.log 2>&1
echo done > chain-ev1.done
