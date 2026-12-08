#!/bin/bash
# mk2.sh NAME TREE PATCH|- GATE PADS: mk.sh with a placement variant: PADS unused functions ahead of the vector path
# (pad_patch.py). Writes mk-NAME.status.
set -uo pipefail
cd ~/buster-fast-bench/3450-claude-epic || exit 1
name=$1; tree=$2; patch=$3; gate=$4; pads=$5
export EXCLUSIVE_OWNER=claude-epic-3450 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3450
rm -f mk-$name.status
{
    git -C $tree checkout -q -- . && git -C $tree checkout -q --detach "$(cat base.commit)" || exit 1
    if [ "$patch" != - ]; then git -C $tree apply "$PWD/$patch" || exit 1; fi
    if [ "$gate" = 1 ]; then python3 gate_patch.py $tree/src/buster/compiler/typed_stream.c || exit 1; fi
    if [ "$pads" != 0 ]; then python3 pad_patch.py $tree/src/buster/compiler/typed_stream.c "$pads" || exit 1; fi
    (cd $tree && ~/buster-fast-bench/exclusive.sh timeout -k 5 560 ./build.sh --config Release) || exit 1
    cp $tree/build/compiler compiler-$name && sha256sum compiler-$name > compiler-$name.sha256
} > mk-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mk-$name.status || echo "failure $status" > mk-$name.status
