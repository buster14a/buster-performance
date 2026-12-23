#!/bin/bash
# queue.sh: the step 1 comparison, one hold of the lock for each line.
cd ~/buster-fast-bench/6090-inline || exit 1
export EXCLUSIVE_OWNER=inline-6090-claude EXCLUSIVE_TITLE="design inlining: step 1 (#6080)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6080
X=~/buster-fast-bench/exclusive.sh
P="0 528 1056 1584 2112 2640 3168 3696"
$X timeout 170 ./run.sh s1 15 "base head" "$P" "sqlite3 lua radbin" > s1a.log 2>&1; echo "a exit $?"
$X timeout 170 ./run.sh s1 11 "base head" "0 528 1056 1584" "raddbg" > s1b.log 2>&1; echo "b exit $?"
$X timeout 170 ./run.sh s1x 11 "base head" "2112 2640 3168 3696" "raddbg" > s1c.log 2>&1; echo "c exit $?"
echo done
