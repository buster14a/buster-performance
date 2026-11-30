#!/bin/bash
# chain-tn1.sh: the next piece on the pull request's head 40feac918 (type-names-1.patch: a record defined where a type
# name is read, a scalar's compound literal, a function's name in parentheses, and a unit the tape path leaves sent
# past the direct path): its product numbers on sqlite3.c, the small units' timing, and the units it leaves compiled
# three ways; a hold a step.
cd ~/buster-fast-bench/3743-claude
./lock.sh "build 40feac918 + the type names' patch" ./tree4.sh 40feac918 ~/buster-fast-bench/3743-claude/type-names-1.patch > tree-type-names-1.log 2>&1
./lock.sh "product, the type names' patch" ./prod.sh tree-main > prod-type-names-1.log 2>&1
cp small/small10.log small/small10-long-double-head.log
./lock.sh "small units, the type names' patch" small/small10.sh > small/small10.log 2>&1
cp small/refused.log small/refused-long-double-head.log
./lock.sh "the units the tape path leaves, three ways" small/refused.sh > small/refused.log 2>&1
echo done > chain-tn1.done
