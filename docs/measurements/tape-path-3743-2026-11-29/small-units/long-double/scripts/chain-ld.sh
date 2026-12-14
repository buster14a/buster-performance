#!/bin/bash
# chain-ld.sh: main's product numbers, then the long double patch's, then the small units' timing; a hold a step.
cd ~/buster-fast-bench/3743-claude
./lock.sh "build main ec87a4b3f" ./tree.sh ec87a4b3f > tree-ec87a4b3f.log 2>&1
./lock.sh "product, main ec87a4b3f" ./prod.sh tree-main > prod-ec87a4b3f.log 2>&1
./lock.sh "build main ec87a4b3f + long double" ./patchtree.sh ec87a4b3f ~/buster-fast-bench/3743-claude/long-double.patch > tree-long-double.log 2>&1
./lock.sh "product, long double" ./prod.sh tree-main > prod-long-double.log 2>&1
./lock.sh "small units, long double" small/small10.sh > small/small10.log 2>&1
echo done > chain-ld.done
