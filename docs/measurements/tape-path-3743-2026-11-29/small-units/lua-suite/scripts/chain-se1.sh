#!/bin/bash
# chain-se1.sh: main at c4b00fb24 (with buster#3811) and the statement expression's spill fix on it
# (stmt-expr-spill-1.patch): each one's product numbers on sqlite3.c; a hold a step.
cd ~/buster-fast-bench/3743-claude
./lock.sh "build main c4b00fb24" ./tree4.sh c4b00fb24 > tree-c4b00fb24.log 2>&1
./lock.sh "product, main c4b00fb24" ./prod.sh tree-main > prod-c4b00fb24.log 2>&1
./lock.sh "build c4b00fb24 + the statement expression's spill" ./tree4.sh c4b00fb24 ~/buster-fast-bench/3743-claude/stmt-expr-spill-1.patch > tree-stmt-expr-spill-1.log 2>&1
./lock.sh "product, the statement expression's spill" ./prod.sh tree-main > prod-stmt-expr-spill-1.log 2>&1
echo done > chain-se1.done
