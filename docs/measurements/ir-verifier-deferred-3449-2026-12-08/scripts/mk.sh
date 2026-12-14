#!/bin/bash
# mk.sh NAME PATCH|-: the base commit with PATCH applied, built Release under the lock twice: plain (compiler-NAME) and
# with the timing patch (compiler-tNAME), each in its own tree, rebuilt in place. Writes mk-NAME.status.
set -uo pipefail
cd ~/buster-fast-bench/3449-claude-epic || exit 1
name=$1; patch=$2
export EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449
rm -f mk-$name.status
{
    for kind in p t; do
        tree=tree-$kind
        git -C $tree fetch -q origin && git -C $tree checkout -q -- . && git -C $tree checkout -q --detach "$(cat base.commit)" || exit 1
        if [ "$patch" != - ]; then git -C $tree apply "$PWD/$patch" || exit 1; fi
        if [ $kind = t ]; then python3 ticks_patch.py $tree || exit 1; fi
        (cd $tree && ~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./build.sh --config Release) || exit 1
        [ $kind = t ] && out=compiler-t$name || out=compiler-$name
        cp $tree/build/compiler $out && sha256sum $out > $out.sha256
    done
} > mk-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mk-$name.status || echo "failure $status" > mk-$name.status
