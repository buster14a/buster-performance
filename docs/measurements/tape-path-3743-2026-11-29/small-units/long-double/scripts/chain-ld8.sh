#!/bin/bash
# chain-ld8.sh: the pull request's head (40feac918): its product numbers on sqlite3.c, and the RAD Debugger's units by
# its tape path and by clang; a hold a step.
cd ~/buster-fast-bench/3743-claude
./lock.sh "build the pull request's head 40feac918" ./tree3.sh 40feac918 > tree-40feac918.log 2>&1
./lock.sh "product, the pull request's head" ./prod.sh tree-main > prod-40feac918.log 2>&1
./lock.sh "the RAD Debugger's units by the tape path and by clang" rad/radtime.sh > rad/radtime.log 2>&1
echo done > chain-ld8.done
