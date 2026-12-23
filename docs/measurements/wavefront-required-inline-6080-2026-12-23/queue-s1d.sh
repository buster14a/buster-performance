#!/bin/bash
cd ~/buster-fast-bench/6090-inline || exit 1
export EXCLUSIVE_OWNER=inline-6090-claude EXCLUSIVE_TITLE="design inlining: step 1 (#6080)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6080
X=~/buster-fast-bench/exclusive.sh
COPIES=4 $X timeout 170 ./run2.sh s1c4 10 "base head" "0 528 1056 1584 2112 2640 3168 3696" "sqlite3" > s1d.log 2>&1; echo "d exit $?"
echo done
