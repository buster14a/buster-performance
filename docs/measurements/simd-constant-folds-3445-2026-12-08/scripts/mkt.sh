#!/bin/bash
# mkt.sh NAME [PATCH]: tree-t at the base commit with PATCH and the optimizer-trace patch (trace.patch, the earlier
# session's: each function's ticks in ir_optimize_verified_path), built Release under the lock: compiler-t-NAME.
set -uo pipefail
cd ~/buster-fast-bench/3445-claude-epic || exit 1
name=$1; patch=${2:-}
export EXCLUSIVE_OWNER=claude-epic-3445 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3445
rm -f mkt-$name.status
{
    tree=tree-t
    if [ ! -d $tree ]; then git clone -q --shared base $tree || exit 1; fi
    git -C $tree fetch -q origin && git -C $tree checkout -q -- . && git -C $tree checkout -q --detach "$(cat base.commit)" || exit 1
    if [ -n "$patch" ]; then git -C $tree apply "$PWD/$patch" || exit 1; fi
    git -C $tree apply "$PWD/trace.patch" || exit 1
    (cd $tree && ~/buster-fast-bench/exclusive.sh timeout -k 5 560 ./build.sh --config Release) || exit 1
    cp $tree/build/compiler compiler-t-$name && sha256sum compiler-t-$name > compiler-t-$name.sha256
} > mkt-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mkt-$name.status || echo "failure $status" > mkt-$name.status
