#!/bin/bash
# tree.sh NAME COMMIT [PATCH]: the tree $TREES/NAME at COMMIT (fetched from GitHub), PATCH applied if given, and its
# Release build (one lock hold). Kept if it is already built at that commit and patch.
set -uo pipefail
. "$(dirname "$0")/common.sh"
name=$1 commit=$2 patch=${3:-}
dir=$TREES/$name
stamp="$commit $( [ -n "$patch" ] && sha256sum < "$patch" | cut -c1-16)"
mkdir -p $TREES $W/results/trees
if [ -x $dir/build/compiler ] && [ "$(cat $dir/.stamp 2>/dev/null)" = "$stamp" ]; then
    echo "tree $name kept"
    exit 0
fi
rm -rf "${dir:?}"
git init -q $dir
git -C $dir fetch -q --depth 1 https://github.com/buster14a/buster $commit || exit 1
git -C $dir checkout -q --detach FETCH_HEAD
if [ -n "$patch" ]; then git -C $dir apply "$patch" || { echo "patch failed"; exit 1; }; cp "$patch" $W/results/trees/$name.patch; fi
git -C $dir rev-parse HEAD > $W/results/trees/$name.commit
git -C $dir diff --stat >> $W/results/trees/$name.commit
(cd $dir && $LOCK timeout -k 15 900 ./build.sh --config Release) > $W/results/trees/$name.build.log 2>&1
[ -x $dir/build/compiler ] || { echo "build failed: $name"; tail -20 $W/results/trees/$name.build.log; exit 1; }
# The build's intermediates (1.3 GB) go: the host's /tmp is a tmpfs every session shares, and a full one failed m4's
# homes5 build. build/compiler is a hard link of the build's executable, which needs nothing else to compile.
rm -rf "${dir:?}/build/cmake"
echo "$stamp" > $dir/.stamp
echo "tree $name built"
