#!/bin/bash
# mk.sh NAME PATCH...: a tree of base.commit with the patches applied and the gate added (add-gate.py), built Release
# under the host's lock, its compiler kept as compiler-NAME. Writes mk-NAME.status.
set -uo pipefail
cd ~/buster-fast-bench/4356-claude || exit 1
name=$1; shift
export EXCLUSIVE_OWNER=claude-4356 EXCLUSIVE_TITLE='GitHub issue #4356: debug relocation batches' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4356
{
    rm -rf tree-$name
    git clone -q --shared base tree-$name && git -C tree-$name checkout -q --detach "$(cat base.commit)" || exit 1
    for patch in "$@"; do git -C tree-$name apply "$PWD/$patch" || exit 1; done
    python3 add-gate.py tree-$name || exit 1
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp tree-$name/build/compiler compiler-$name && sha256sum compiler-$name > compiler-$name.sha256
} > mk-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mk-$name.status || echo "failure $status" > mk-$name.status
