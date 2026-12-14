#!/bin/bash
# mkb.sh NAME COMMIT PATCH...: a worktree of the commit with the patches applied, built Release under the lock, its
# compiler kept as compiler-NAME, then linked again at four placements of bind_benchmark.c's code (./build.sh shifts),
# kept as compiler-NAMEsSHIFT. A hold of the lock a build. Writes mkb-NAME.status.
set -uo pipefail
cd ~/buster-fast-bench/3453-claude-epic || exit 1
name=$1; commit=$2; shift 2
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
rm -f mkb-$name.status
(
    git -C base cat-file -e "$commit" || git -C base fetch -q --depth 1 origin "$commit" || exit 1
    git -C base worktree prune
    [ -d tree-$name ] || git -C base worktree add -q -f --detach "$PWD/tree-$name" "$commit" || exit 1
    for patch in "$@"; do git -C tree-$name apply "$PWD/$patch" || exit 1; done
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp tree-$name/build/compiler compiler-$name && sha256sum compiler-$name > compiler-$name.sha256
    rm -rf shifts-$name
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1200 ./build.sh shifts --config Release ../shifts-$name bind_benchmark.c 64 448 1024 2560) || exit 1
    for s in 64 448 1024 2560; do cp shifts-$name/compiler-$s compiler-${name}s$s || exit 1; done
    sha256sum compiler-${name}s* > shift-$name.sha256
) > mkb-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mkb-$name.status || echo "failure $status" > mkb-$name.status
