#!/bin/bash
# work.sh: the tree `work` is base's commit with the patch on standard input applied, built (Release) incrementally.
set -euo pipefail
. "$(dirname "$0")/common.sh"
cd $W
if [ ! -d $W/work ]; then cp -a $W/base $W/work; fi
cat > $W/work.patch
git -C $W/work checkout -q -- . && git -C $W/work clean -q -fd -e build
git -C $W/work apply $W/work.patch
git -C $W/work status --short
(cd $W/work && $LOCK timeout -k 15 1500 ./build.sh --config Release) > $W/results/build-work.log 2>&1 || { tail -30 $W/results/build-work.log; exit 1; }
tail -2 $W/results/build-work.log
