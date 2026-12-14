#!/bin/bash
# confirm.sh NAME: the third pass, of the head as merged. NAME is the candidate variants-job.sh built
# (/tmp/3817-claude-link4/compiler-NAME, its tree in results/candidates/NAME.tree); the base's build, the inputs and
# the runner are the second pass's. Then the outputs' check and every program's job, as run.sh runs them, and hello
# by --lanes 4 over 101 rounds.
set -euo pipefail
W4=/tmp/3817-claude-link4
W5=/tmp/3817-claude-link5
mkdir -p $W5/scripts $W5/results $W5/inputs $W5/lists
cp $W4/scripts/common.sh $W4/scripts/check-job.sh $W4/scripts/link-job.sh $W4/scripts/hello4-job.sh $W4/scripts/summarize.py $W5/scripts/
sed -i "s|^W=/tmp/3817-claude-link4|W=/tmp/3817-claude-link5|; s|EXCLUSIVE_OWNER=3817-claude-link4|EXCLUSIVE_OWNER=3817-claude-link5|" $W5/scripts/common.sh
cp $W4/compiler-base $W5/compiler-base
cp $W4/compiler-$1 $W5/compiler-head
cp $W4/inputs/* $W5/inputs/
cp $W4/runlist $W5/runlist
cp $W4/results/base.commit $W4/results/base.tree $W4/results/build.base.log $W5/results/
cp $W4/results/candidates/$1.tree $W5/results/head.tree
cp $W4/results/candidates/build.$1.log $W5/results/build.head.log
cd $W5
. scripts/common.sh
scripts/check-job.sh
for p in $PROGRAMS; do
    scripts/link-job.sh $p 11
done
scripts/hello4-job.sh 101
echo confirm-done
