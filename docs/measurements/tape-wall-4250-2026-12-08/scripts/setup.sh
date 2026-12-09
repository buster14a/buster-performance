#!/bin/bash
# #4250 on the 9700X: the base (main) and the head (the -Wall variant) cloned and built (Release), each build under the lock.
set -u
D=$HOME/buster-fast-bench/4250-claude
export EXCLUSIVE_OWNER=4250-claude EXCLUSIVE_TITLE="buster#4250: tape -Wall variant G1/G2" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4250
cd $D
for t in base head; do
  rev=$([ $t = base ] && echo e5cd1edc44508e5f6a7eb28fc95df1df9b59e61d || echo 7e70c86de029fc4c84364dd3ecb9d3e364301a1c)
  if [ ! -d $t ]; then git clone -q https://github.com/buster14a/buster $t; fi
  git -C $t fetch -q origin claude/tape-warnings-4250 2>/dev/null
  git -C $t checkout -q $rev && echo "$t at $(git -C $t rev-parse HEAD)"
done
for t in base head; do
  (cd $D/$t && ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > $D/results/build-$t.log 2>&1; echo "build $t $?")
done
echo setup-done
