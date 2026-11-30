#!/bin/bash
# chain-ld7.sh: the pull request's merge with main 580cfc785 with the increment's rare case marked cold
# (long-double-6.patch): its product numbers on sqlite3.c, the small units' timing, and a sweep of eight placements of
# the tape harness against main's sources (int/src-m580, int/src-ld6); a hold a step.
cd ~/buster-fast-bench/3743-claude
./lock.sh "build main 580cfc785 + long double, cold increment" ./tree2.sh 580cfc785 ~/buster-fast-bench/3743-claude/long-double-6.patch > tree-long-double-6.log 2>&1
./lock.sh "product, long double on 580cfc785, cold increment" ./prod.sh tree-main > prod-long-double-6.log 2>&1
cp small/small10.log small/small10-fifth-build.log
./lock.sh "small units, long double on 580cfc785, cold increment" small/small10.sh > small/small10.log 2>&1
echo prod > chain-ld7.done
(cd int && ./sweep.sh ld6 m580 ld6 > sweep-ld6.out 2>&1)
echo done > chain-ld7.done
