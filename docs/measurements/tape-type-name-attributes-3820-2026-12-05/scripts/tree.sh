#!/bin/bash
# tree.sh NAME COMMIT [BUNDLE]: the tree NAME at COMMIT (fetched from GitHub, or from BUNDLE) and its Release build.
set -euo pipefail
. "$(dirname "$0")/common.sh"
name=$1; commit=$2; bundle=${3:-}
cd $W
if [ ! -d $W/$name/.git ]; then git init -q $W/$name; fi
if [ -n "$bundle" ]; then
    git -C $W/$name fetch -q https://github.com/buster14a/buster b85dfba818a07639c5e3d9d56be55c044d50df52 || true
    git -C $W/$name fetch -q "$bundle" "$commit" 2>/dev/null || git -C $W/$name fetch -q "$bundle"
else
    git -C $W/$name fetch -q --depth 1 https://github.com/buster14a/buster $commit
fi
git -C $W/$name checkout -q --detach $commit
git -C $W/$name rev-parse HEAD
(cd $W/$name && $LOCK timeout -k 15 1500 ./build.sh --config Release) > $W/results/build-$name.log 2>&1
tail -3 $W/results/build-$name.log
ls -la $W/$name/build/compiler
