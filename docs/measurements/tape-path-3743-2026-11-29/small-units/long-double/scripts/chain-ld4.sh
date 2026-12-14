#!/bin/bash
# chain-ld4.sh: the long double patch as it lands (its hooks behind the rare paths) on main ec87a4b3f: its product
# numbers and the small units' timing; a hold a step.
cd ~/buster-fast-bench/3743-claude
./lock.sh "build main ec87a4b3f + long double, as it lands" ./patchtree.sh ec87a4b3f ~/buster-fast-bench/3743-claude/long-double-3.patch > tree-long-double-3.log 2>&1
./lock.sh "product, long double, as it lands" ./prod.sh tree-main > prod-long-double-3.log 2>&1
cp small/small10.log small/small10-second-build.log
./lock.sh "small units, long double, as it lands" small/small10.sh > small/small10.log 2>&1
echo done > chain-ld4.done
