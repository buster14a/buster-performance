#!/bin/bash
# mk.sh NAME TREE PATCH...: TREE at the base commit with the patches applied, built Release under the lock, its
# compiler kept as compiler-NAME. Writes mk-NAME.status.
set -uo pipefail
cd ~/buster-fast-bench/3452-claude-epic || exit 1
name=$1; tree=$2; shift 2
export EXCLUSIVE_OWNER=claude-epic-3452 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3452
rm -f mk-$name.status
{
    git -C $tree checkout -q -- . && git -C $tree checkout -q --detach "$(cat base.commit)" || exit 1
    for patch in "$@"; do git -C $tree apply "$PWD/$patch" || exit 1; done
    (cd $tree && ~/buster-fast-bench/exclusive.sh timeout -k 5 560 ./build.sh --config Release) || exit 1
    cp $tree/build/compiler compiler-$name && sha256sum compiler-$name > compiler-$name.sha256
} > mk-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mk-$name.status || echo "failure $status" > mk-$name.status
