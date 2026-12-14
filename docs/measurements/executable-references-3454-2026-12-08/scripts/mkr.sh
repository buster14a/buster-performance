#!/bin/bash
# mkr.sh NAME COMMIT PATCH...: a worktree of the commit with the patches applied, built Release under the lock, its
# compiler kept as rf/compiler-NAME, then linked again at four placements of executable_benchmark.c's code
# (./build.sh shifts), kept as rf/compiler-NAMEsSHIFT. A hold of the lock a build. Writes rf/mkr-NAME.status. With TREE,
# the worktree is rf/tree-TREE, an earlier build's, put back to its commit first: an incremental build. SHIFTS=0
# builds the compiler alone.
set -uo pipefail
cd ~/buster-fast-bench/3453-claude-epic || exit 1
mkdir -p rf
name=$1; commit=$2; shift 2
tree=${TREE:-$name}
export EXCLUSIVE_OWNER=claude-epic-3454 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
rm -f rf/mkr-$name.status
(
    git -C base cat-file -e "$commit" 2>/dev/null || git -C base fetch -q origin "$commit" || exit 1
    git -C base worktree prune
    if [ -d rf/tree-$tree ]; then git -C rf/tree-$tree checkout -q . || exit 1; else git -C base worktree add -q -f --detach "$PWD/rf/tree-$tree" "$commit" || exit 1; fi
    for patch in "$@"; do git -C rf/tree-$tree apply "$PWD/rf/$patch" || exit 1; done
    (cd rf/tree-$tree && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp rf/tree-$tree/build/compiler rf/compiler-$name && sha256sum rf/compiler-$name > rf/compiler-$name.sha256
    if [ "${SHIFTS:-1}" = 1 ]; then
        (cd rf/tree-$tree && ~/buster-fast-bench/exclusive.sh timeout -k 5 1200 ./build.sh shifts --config Release ../shifts-$name executable_benchmark.c 64 448 1024 2560) || exit 1
        for s in 64 448 1024 2560; do cp rf/shifts-$name/compiler-$s rf/compiler-${name}s$s || exit 1; done
        sha256sum rf/compiler-${name}s* > rf/shift-$name.sha256
    fi
) > rf/mkr-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > rf/mkr-$name.status || echo "failure $status" > rf/mkr-$name.status
