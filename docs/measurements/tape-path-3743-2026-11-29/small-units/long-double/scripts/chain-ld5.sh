#!/bin/bash
# chain-ld5.sh: the long double patch with its literals converted where they are compiled, on main ec87a4b3f: its
# product numbers and the small units' timing; a hold a step.
cd ~/buster-fast-bench/3743-claude
./lock.sh "build main ec87a4b3f + long double, literals at use" ./patchtree.sh ec87a4b3f ~/buster-fast-bench/3743-claude/long-double-4.patch > tree-long-double-4.log 2>&1
./lock.sh "product, long double, literals at use" ./prod.sh tree-main > prod-long-double-4.log 2>&1
cp small/small10.log small/small10-third-build.log
./lock.sh "small units, long double, literals at use" small/small10.sh > small/small10.log 2>&1
echo done > chain-ld5.done
