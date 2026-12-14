#!/bin/bash
# mkm.sh NAME [PATCH]: tree-NAME at the base commit with PATCH and the timing patch, built Release under the lock;
# its compiler kept as compiler-NAME. Writes mkm-NAME.status.
set -uo pipefail
cd ~/buster-fast-bench/3445-claude-epic || exit 1
name=$1; patch=${2:-}
export EXCLUSIVE_OWNER=claude-epic-3445 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3445
rm -f mkm-$name.status
{
    tree=tree-$name
    if [ ! -d $tree ]; then git clone -q --shared base $tree || exit 1; fi
    git -C $tree fetch -q origin && git -C $tree checkout -q -- . && git -C $tree checkout -q --detach "$(cat base.commit)" || exit 1
    if [ -n "$patch" ]; then git -C $tree apply "$PWD/$patch" || exit 1; fi
    python3 measure_patch.py $tree || exit 1
    (cd $tree && ~/buster-fast-bench/exclusive.sh timeout -k 5 560 ./build.sh --config Release) || exit 1
    cp $tree/build/compiler compiler-$name && sha256sum compiler-$name > compiler-$name.sha256
} > mkm-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mkm-$name.status || echo "failure $status" > mkm-$name.status
