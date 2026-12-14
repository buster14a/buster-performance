#!/bin/bash
# sub.sh NAME TREE PATCH|- SHIFT...: rf/tree-TREE put back to its commit, PATCH applied, built Release (incremental) and
# linked again with SHIFT bytes of padding before executable_benchmark.c's code, kept as rf/compiler-NAMEsSHIFT. A hold
# of the lock a build. Writes rf/sub-NAME.status.
set -uo pipefail
cd ~/buster-fast-bench/4480-claude || exit 1
name=$1; tree=$2; patch=$3; shift 3
export EXCLUSIVE_OWNER=claude-4480 EXCLUSIVE_TITLE='GitHub issue #4480' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4480
rm -f rf/sub-$name.status
(
    git -C rf/tree-$tree checkout -q . || exit 1
    if [ "$patch" != - ]; then git -C rf/tree-$tree apply "$PWD/rf/$patch" || exit 1; fi
    (cd rf/tree-$tree && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cmp rf/tree-$tree/build/compiler rf/compiler-$name || exit 1
    (cd rf/tree-$tree && ~/buster-fast-bench/exclusive.sh timeout -k 5 1200 ./build.sh shifts --config Release ../sub-$name executable_benchmark.c "$@") || exit 1
    for s in "$@"; do cp rf/sub-$name/compiler-$s rf/compiler-${name}s$s || exit 1; done
) > rf/sub-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > rf/sub-$name.status || echo "failure $status" > rf/sub-$name.status
