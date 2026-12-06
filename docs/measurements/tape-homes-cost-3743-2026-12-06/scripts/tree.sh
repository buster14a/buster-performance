#!/bin/bash
# tree.sh NAME COMMIT [PATCH]: the tree $TREES/NAME at COMMIT (fetched from GitHub), PATCH applied if given; its Release
# build for znver5 without debug information, linked at each of $PLACEMENTS into $SHIFTS/NAME/compiler-SHIFT (one lock
# hold, `./build.sh shifts`). Kept if it is already built at that commit and patch.
set -uo pipefail
. "$(dirname "$0")/common.sh"
name=$1 commit=$2 patch=${3:+$(realpath $3)}
dir=$TREES/$name
stamp="$commit $( [ -n "$patch" ] && sha256sum < "$patch" | cut -c1-16)"
mkdir -p $TREES $SHIFTS $W/results/trees
if [ -x $SHIFTS/$name/compiler-0 ] && [ "$(cat $dir/.stamp 2>/dev/null)" = "$stamp" ]; then
    echo "tree $name kept"
    exit 0
fi
rm -rf "${dir:?}" "${SHIFTS:?}/$name"
git init -q $dir
git -C $dir fetch -q --depth 1 https://github.com/buster14a/buster $commit || exit 1
git -C $dir checkout -q --detach FETCH_HEAD
if [ -n "$patch" ]; then git -C $dir apply "$patch" || { echo "patch failed"; exit 1; }; cp "$patch" $W/results/trees/$name.patch; fi
git -C $dir rev-parse HEAD > $W/results/trees/$name.commit
git -C $dir diff --stat >> $W/results/trees/$name.commit
mkdir -p $SHIFTS/$name
(cd $dir && $LOCK timeout -k 15 1200 env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh shifts --config Release $SHIFTS/$name c_tape.c $PLACEMENTS) > $W/results/trees/$name.build.log 2>&1
for p in $PLACEMENTS; do
    [ -x $SHIFTS/$name/compiler-$p ] || { echo "build failed: $name"; tail -20 $W/results/trees/$name.build.log; exit 1; }
done
sha256sum $SHIFTS/$name/compiler-* | sed "s|$SHIFTS/||" >> $W/results/trees/$name.commit
rm -rf "${dir:?}/build/cmake"
echo "$stamp" > $dir/.stamp
echo "tree $name built"
