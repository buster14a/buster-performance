#!/bin/bash
# mk.sh NAME PATCH...: a tree of the base commit with the patches applied, built Release under the lock, its compiler
# kept as compiler-NAME. Writes mk-NAME.status.
set -uo pipefail
cd ~/buster-fast-bench/3453-debug-claude-fable || exit 1
name=$1; shift
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='debug relocations rare batches' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
{
    git -C ../3449-claude-fable/base fetch -q origin "$(cat base.commit)" || git -C ../3449-claude-fable/base cat-file -e "$(cat base.commit)" || exit 1
    git clone -q --shared ../3449-claude-fable/base tree-$name && git -C tree-$name checkout -q --detach "$(cat base.commit)" || exit 1
    for patch in "$@"; do git -C tree-$name apply "$PWD/$patch" || exit 1; done
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp tree-$name/build/compiler compiler-$name && sha256sum compiler-$name > compiler-$name.sha256
} > mk-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mk-$name.status || echo "failure $status" > mk-$name.status
