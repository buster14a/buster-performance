#!/bin/bash
# mkc2.sh NAME PATCH: the base commit with PATCH, the census patch and its by-opcode extension, built Release under
# the lock (compiler-oNAME).
set -uo pipefail
cd ~/buster-fast-bench/3449-claude-epic || exit 1
name=$1; patch=$2
export EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4317
rm -f mkc2-$name.status
{
    tree=tree-t
    git -C $tree fetch -q origin && git -C $tree checkout -q -- . && git -C $tree checkout -q --detach "$(cat base.commit)" || exit 1
    git -C $tree apply "$PWD/$patch" || exit 1
    python3 census_patch.py $tree || exit 1
    python3 census2_patch.py $tree || exit 1
    (cd $tree && ~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./build.sh --config Release) || exit 1
    cp $tree/build/compiler compiler-o$name && sha256sum compiler-o$name > compiler-o$name.sha256
} > mkc2-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mkc2-$name.status || echo "failure $status" > mkc2-$name.status
