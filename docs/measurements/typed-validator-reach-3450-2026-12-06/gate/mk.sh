#!/bin/bash
# mk.sh NAME PATCH|-: a tree of the base commit with PATCH applied, built Release under the lock, its compiler kept as
# compiler-NAME. Writes mk-NAME.status.
set -uo pipefail
cd ~/buster-fast-bench/3450-validator-claude-fable || exit 1
name=$1; patch=$2
export EXCLUSIVE_OWNER=claude-fable-3450 EXCLUSIVE_TITLE='Phase D takeover: typed-stream validator' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3450
rm -f mk-$name.status
{
    rm -rf tree-$name
    git clone -q --shared ../3449-claude-fable/base tree-$name && git -C tree-$name checkout -q --detach "$(cat base.commit)" || exit 1
    if [ "$patch" != - ]; then git -C tree-$name apply "$PWD/$patch" || exit 1; fi
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp tree-$name/build/compiler compiler-$name && sha256sum compiler-$name > compiler-$name.sha256
    rm -rf tree-$name/build
} > mk-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mk-$name.status || echo "failure $status" > mk-$name.status
