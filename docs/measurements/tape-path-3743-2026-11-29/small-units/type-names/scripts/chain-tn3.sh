#!/bin/bash
# chain-tn3.sh: main at f21383c3c (with the tape path's -g) and the type names' branch merged with it
# (type-names-2.patch): each one's product numbers on sqlite3.c; a hold a step.
cd ~/buster-fast-bench/3743-claude
./lock.sh "build main f21383c3c" ./tree4.sh f21383c3c > tree-f21383c3c.log 2>&1
./lock.sh "product, main f21383c3c" ./prod.sh tree-main > prod-f21383c3c.log 2>&1
./lock.sh "build f21383c3c + the type names, merged" ./tree4.sh f21383c3c ~/buster-fast-bench/3743-claude/type-names-2.patch > tree-type-names-2.log 2>&1
./lock.sh "product, the type names merged with -g" ./prod.sh tree-main > prod-type-names-2.log 2>&1
echo done > chain-tn3.done
