#!/bin/bash
# mkr.sh NAME COMMIT PATCH...: a worktree of the commit with the patches applied, built Release under the lock, its
# compiler kept as rf/compiler-NAME, then linked again at four placements of executable_benchmark.c's code
# (./build.sh shifts), kept as rf/compiler-NAMEsSHIFT. A hold of the lock a build. Writes rf/mkr-NAME.status.
set -uo pipefail
cd ~/buster-fast-bench/4482-claude || exit 1
. ./env.sh
mkdir -p rf
name=$1; commit=$2; shift 2
rm -f rf/mkr-$name.status
(
    git -C base cat-file -e "$commit" 2>/dev/null || git -C base fetch -q origin "$commit" || exit 1
    git -C base worktree prune
    if [ -d rf/tree-$name ]; then git -C rf/tree-$name checkout -q . || exit 1; else git -C base worktree add -q -f --detach "$PWD/rf/tree-$name" "$commit" || exit 1; fi
    for patch in "$@"; do git -C rf/tree-$name apply "$PWD/rf/$patch" || exit 1; done
    (cd rf/tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp rf/tree-$name/build/compiler rf/compiler-$name && sha256sum rf/compiler-$name > rf/compiler-$name.sha256
    (cd rf/tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1200 ./build.sh shifts --config Release ../shifts-$name executable_benchmark.c 64 448 1024 2560) || exit 1
    for s in 64 448 1024 2560; do cp rf/shifts-$name/compiler-$s rf/compiler-${name}s$s || exit 1; done
    sha256sum rf/compiler-${name}s* > rf/shift-$name.sha256
) > rf/mkr-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > rf/mkr-$name.status || echo "failure $status" > rf/mkr-$name.status
