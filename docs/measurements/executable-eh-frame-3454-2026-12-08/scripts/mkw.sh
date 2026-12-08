#!/bin/bash
# mkw.sh NAME COMMIT PATCH...: a worktree of the commit with the patches applied, built Release under the lock, its
# compiler kept as eh/compiler-NAME, then linked again at four placements of executable_benchmark.c's code
# (./build.sh shifts), kept as eh/compiler-NAMEsSHIFT. A hold of the lock a build. Writes eh/mkw-NAME.status. With TREE,
# the worktree is eh/tree-TREE, an earlier build's, put back to its commit first: an incremental build. SHIFTS=0
# builds the compiler alone.
set -uo pipefail
cd ~/buster-fast-bench/3453-claude-epic || exit 1
mkdir -p eh
name=$1; commit=$2; shift 2
tree=${TREE:-$name}
export EXCLUSIVE_OWNER=claude-epic-3454 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
rm -f eh/mkw-$name.status
(
    git -C base cat-file -e "$commit" 2>/dev/null || git -C base fetch -q origin main || exit 1
    git -C base worktree prune
    if [ -d eh/tree-$tree ]; then git -C eh/tree-$tree checkout -q . || exit 1; else git -C base worktree add -q -f --detach "$PWD/eh/tree-$tree" "$commit" || exit 1; fi
    for patch in "$@"; do git -C eh/tree-$tree apply "$PWD/eh/$patch" || exit 1; done
    (cd eh/tree-$tree && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp eh/tree-$tree/build/compiler eh/compiler-$name && sha256sum eh/compiler-$name > eh/compiler-$name.sha256
    if [ "${SHIFTS:-1}" = 1 ]; then
        (cd eh/tree-$tree && ~/buster-fast-bench/exclusive.sh timeout -k 5 1200 ./build.sh shifts --config Release ../shifts-$name executable_benchmark.c 64 448 1024 2560) || exit 1
        for s in 64 448 1024 2560; do cp eh/shifts-$name/compiler-$s eh/compiler-${name}s$s || exit 1; done
        sha256sum eh/compiler-${name}s* > eh/shift-$name.sha256
    fi
) > eh/mkw-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > eh/mkw-$name.status || echo "failure $status" > eh/mkw-$name.status
