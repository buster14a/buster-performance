#!/bin/bash
# mke.sh NAME COMMIT PATCH...: a worktree of the commit with the patches applied, built Release under the lock, its
# compiler kept as eh/compiler-NAME. Writes eh/mke-NAME.status.
set -uo pipefail
cd ~/buster-fast-bench/3453-claude-epic || exit 1
mkdir -p eh
name=$1; commit=$2; shift 2
export EXCLUSIVE_OWNER=claude-epic-3454 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
rm -f eh/mke-$name.status
(
    git -C base cat-file -e "$commit" 2>/dev/null || git -C base fetch -q origin main || exit 1
    git -C base worktree prune
    if [ -d eh/tree-$name ]; then git -C eh/tree-$name checkout -q . || exit 1; else git -C base worktree add -q -f --detach "$PWD/eh/tree-$name" "$commit" || exit 1; fi
    for patch in "$@"; do git -C eh/tree-$name apply "$PWD/eh/$patch" || exit 1; done
    (cd eh/tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp eh/tree-$name/build/compiler eh/compiler-$name && sha256sum eh/compiler-$name > eh/compiler-$name.sha256
) > eh/mke-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > eh/mke-$name.status || echo "failure $status" > eh/mke-$name.status
