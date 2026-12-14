#!/bin/bash
# chain-ld6.sh: main at 580cfc785 (with the RAD Debugger's work) and the pull request's merge with it
# (long-double-5.patch): each one's product numbers on sqlite3.c and the small units' timing; a hold a step.
cd ~/buster-fast-bench/3743-claude
./lock.sh "build main 580cfc785" ./tree2.sh 580cfc785 > tree-580cfc785.log 2>&1
./lock.sh "product, main 580cfc785" ./prod.sh tree-main > prod-580cfc785.log 2>&1
cp small/small10.log small/small10-fourth-build.log
./lock.sh "small units, main 580cfc785" small/small10.sh > small/small10-main-580cfc785.log 2>&1
./lock.sh "build main 580cfc785 + long double" ./tree2.sh 580cfc785 ~/buster-fast-bench/3743-claude/long-double-5.patch > tree-long-double-5.log 2>&1
./lock.sh "product, long double on 580cfc785" ./prod.sh tree-main > prod-long-double-5.log 2>&1
./lock.sh "small units, long double on 580cfc785" small/small10.sh > small/small10.log 2>&1
echo done > chain-ld6.done
