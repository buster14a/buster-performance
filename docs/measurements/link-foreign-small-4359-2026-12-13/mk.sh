#!/bin/bash
# mk.sh NAME COMMIT [PATCH...]: a tree of COMMIT with the patches applied, built Release under the lock, its compiler
# kept as compiler-NAME. Writes mk-NAME.status.
set -uo pipefail
cd ~/buster-fast-bench/4359-claude || exit 1
name=$1; commit=$2; shift 2
export EXCLUSIVE_OWNER=claude-4359 EXCLUSIVE_TITLE='GitHub issue #4359' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4359
(
    rm -rf tree-$name
    git clone -q --shared base tree-$name && git -C tree-$name checkout -q --detach "$commit" || exit 1
    for patch in "$@"; do git -C tree-$name apply "$PWD/$patch" || exit 1; done
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp tree-$name/build/compiler compiler-$name && sha256sum compiler-$name > compiler-$name.sha256
) > mk-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mk-$name.status || echo "failure $status" > mk-$name.status
