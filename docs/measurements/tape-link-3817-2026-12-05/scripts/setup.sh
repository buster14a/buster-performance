#!/bin/bash
# The tree at COMMIT and its Release build (one lock hold).
set -euo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $W/results $T
cd $W
if [ ! -d $W/tree ]; then git init -q $W/tree; fi
git -C $W/tree fetch -q --depth 1 https://github.com/buster14a/buster $COMMIT
git -C $W/tree checkout -q --detach FETCH_HEAD
git -C $W/tree rev-parse HEAD > results/buster.commit
(cd $W/tree && $LOCK timeout -k 15 900 ./build.sh --config Release) > results/build.log 2>&1
echo setup-done
