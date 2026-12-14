#!/bin/bash
# mkp.sh NAME [PATCH]: tree-p at the base commit with PATCH and nothing else,
# built Release under the lock: compiler-p-NAME.
set -uo pipefail
cd ~/buster-fast-bench/3445-claude-epic || exit 1
name=$1; patch=${2:-}
export EXCLUSIVE_OWNER=claude-epic-3445 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3445
rm -f mkp-$name.status
{
    tree=tree-p
    if [ ! -d $tree ]; then git clone -q --shared base $tree || exit 1; fi
    git -C $tree fetch -q origin && git -C $tree checkout -q -- . && git -C $tree checkout -q --detach "$(cat base.commit)" || exit 1
    if [ -n "$patch" ]; then git -C $tree apply "$PWD/$patch" || exit 1; fi
    (cd $tree && ~/buster-fast-bench/exclusive.sh timeout -k 5 560 ./build.sh --config Release) || exit 1
    cp $tree/build/compiler compiler-p-$name && sha256sum compiler-p-$name > compiler-p-$name.sha256
} > mkp-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mkp-$name.status || echo "failure $status" > mkp-$name.status
