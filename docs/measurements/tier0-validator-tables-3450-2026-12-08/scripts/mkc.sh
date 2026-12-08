#!/bin/bash
# mkc.sh NAME: the base commit with census_patch.py applied, built Release under the lock in tree-c: compiler-NAME.
set -uo pipefail
cd ~/buster-fast-bench/3450-claude-epic || exit 1
name=$1
export EXCLUSIVE_OWNER=claude-epic-3450 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3450
rm -f mk-$name.status
{
    tree=tree-c
    git -C $tree fetch -q origin && git -C $tree checkout -q -- . && git -C $tree checkout -q --detach "$(cat base.commit)" || exit 1
    python3 census_patch.py $tree/src/buster/compiler/typed_stream.c || exit 1
    (cd $tree && ~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./build.sh --config Release) || exit 1
    cp $tree/build/compiler compiler-$name && sha256sum compiler-$name > compiler-$name.sha256
} > mk-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mk-$name.status || echo "failure $status" > mk-$name.status
