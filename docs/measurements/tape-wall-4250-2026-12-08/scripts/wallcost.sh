#!/bin/bash
# #4250: what -Wall costs the tape path: plain -c (A) against -Wall -c (B), both the head compiler on the tape path, CPU 2.
set -u
D=$HOME/buster-fast-bench/4250-claude
export EXCLUSIVE_OWNER=4250-claude EXCLUSIVE_TITLE="buster#4250: tape -Wall variant cost" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4250
cd $D/work
for c in sqlite lua; do
  ~/buster-fast-bench/exclusive.sh bash -c "taskset -c 2 $D/abrun $D/head/build/compiler 11 $D/lists/$c.P $D/lists/$c.A; echo exit \$?" > $D/results/cost-$c.txt 2>&1
  echo "cost $c $?"
done
echo cost-done
