#!/bin/bash
# mk.sh NAME COMMIT [PATCH...]: tree-NAME at COMMIT (made, or moved there if it exists: an incremental build) with the
# patches applied, built Release under the lock, its compiler kept as compiler-NAME, then linked again at four
# placements of import_benchmark.c's code, kept as compiler-NAMEsSHIFT. A hold of the lock a build. Writes
# mk-NAME.status. SOURCE (default import_benchmark.c) names the unit the placements shift; SHIFTS=0 skips them.
set -uo pipefail
cd ~/buster-fast-bench/3453-claude-epic || exit 1
name=$1; commit=$2; shift 2
source=${SOURCE:-import_benchmark.c}
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
rm -f mk-$name.status
(
    git -C base fetch -q origin "$commit" || git -C base cat-file -e "$commit" || exit 1
    commit=$(git -C base rev-parse "$commit^{commit}" 2>/dev/null || git -C base rev-parse FETCH_HEAD)
    if [ -d tree-$name ]; then
        git -C tree-$name checkout -q -f --detach "$commit" || exit 1
    else
        git -C base worktree prune; git -C base worktree add -q -f --detach "$PWD/tree-$name" "$commit" || exit 1
    fi
    for patch in "$@"; do git -C tree-$name apply "$PWD/$patch" || exit 1; done
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp tree-$name/build/compiler compiler-$name && sha256sum compiler-$name > compiler-$name.sha256
    if [ "${SHIFTS:-1}" != 0 ]; then
        rm -rf shifts-$name
        (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1200 ./build.sh shifts --config Release ../shifts-$name $source 64 448 1024 2560) || exit 1
        for s in 64 448 1024 2560; do cp shifts-$name/compiler-$s compiler-${name}s$s || exit 1; done
        sha256sum compiler-${name}s* > shift-$name.sha256
    fi
) > mk-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mk-$name.status || echo "failure $status" > mk-$name.status
