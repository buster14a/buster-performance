#!/bin/bash
# mkd.sh NAME COMMIT PATCH...: a tree of the commit with the patches applied, built Release under the lock, its compiler
# kept as compiler-NAME. Writes mk-NAME.status.
set -uo pipefail
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
name=$1; commit=$2; shift 2
export EXCLUSIVE_OWNER=claude-fable-3429 EXCLUSIVE_TITLE='assembler layout relaxation' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3429
{
    git -C ../3449-claude-fable/base fetch -q origin "$commit" || git -C ../3449-claude-fable/base cat-file -e "$commit" || exit 1
    git clone -q --shared ../3449-claude-fable/base tree-$name && git -C tree-$name checkout -q --detach "$commit" || exit 1
    for patch in "$@"; do git -C tree-$name apply "$PWD/$patch" || exit 1; done
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp tree-$name/build/compiler compiler-$name && sha256sum compiler-$name > compiler-$name.sha256
} > mk-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mk-$name.status || echo "failure $status" > mk-$name.status
