#!/bin/bash
# chain-ld3.sh: after chain-ld2.sh: the final long double patch on main ec87a4b3f, its product numbers, the small
# units' timing; a hold a step.
cd ~/buster-fast-bench/3743-claude
until [ -f chain-ld2.done ]; do sleep 10; done
./lock.sh "build main ec87a4b3f + long double, final" ./patchtree.sh ec87a4b3f ~/buster-fast-bench/3743-claude/long-double-2.patch > tree-long-double-2.log 2>&1
./lock.sh "product, long double, final" ./prod.sh tree-main > prod-long-double-2.log 2>&1
cp small/small10.log small/small10-first-build.log
./lock.sh "small units, long double, final" small/small10.sh > small/small10.log 2>&1
echo done > chain-ld3.done
