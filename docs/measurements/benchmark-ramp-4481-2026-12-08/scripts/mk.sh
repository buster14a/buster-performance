#!/bin/bash
# mk.sh NAME [PATCH]: build tree NAME (a copy of main at the base commit, PATCH applied) Release under the lock.
set -uo pipefail
cd ~/buster-fast-bench/4481-claude || exit 1
name=$1; patch=${2:-}
export EXCLUSIVE_OWNER=claude-4481 EXCLUSIVE_TITLE='plain blocks row modes (#4481)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4481
rm -f mk-$name.status
{
    if [ ! -d tree-$name ]; then git clone -q --shared main tree-$name && git -C tree-$name checkout -q --detach $(cat base.commit) || exit 1; fi
    git -C tree-$name checkout -q -- . 
    if [ -n "$patch" ]; then git -C tree-$name apply "$PWD/$patch" || exit 1; fi
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp tree-$name/build/compiler compiler-$name && sha256sum compiler-$name > compiler-$name.sha256
} > mk-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > mk-$name.status || echo "failure $status" > mk-$name.status
