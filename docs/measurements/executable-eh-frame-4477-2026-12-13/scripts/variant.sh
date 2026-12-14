#!/bin/bash
# variant.sh NAME ROUNDS [OTHER...]: builds tree NAME (Release, under the lock), copies its compiler to bin/NAME and runs
# ab.sh rNAME ROUNDS base NAME OTHER...
set -u
name=$1
rounds=$2
shift 2
cd ~/buster-fast-bench/4477-claude
export EXCLUSIVE_OWNER=claude-4477 EXCLUSIVE_TITLE="GitHub issue #4477" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4477
(cd $name && timeout 1500 ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > ../build-$name.log 2>&1) || { echo "build failed" > r$name.failed; exit 1; }
cp $name/build/compiler bin/$name
scripts/ab.sh r$name "$rounds" base $name "$@"
echo done > r$name/done
