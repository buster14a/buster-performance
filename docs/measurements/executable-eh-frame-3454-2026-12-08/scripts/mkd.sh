#!/bin/bash
# mkd.sh NAME: eh/tree-NAME with diag.py's edit, built again (Release, under the lock), kept as eh/compiler-NAMEd.
cd ~/buster-fast-bench/3453-claude-epic/eh || exit 1
name=$1
export EXCLUSIVE_OWNER=claude-epic-3454 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
rm -f mkd-$name.status
(
    python3 diag.py tree-$name/src/buster/compiler/executable_benchmark.c || exit 1
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp tree-$name/build/compiler compiler-${name}d
) > mkd-$name.log 2>&1
[ $? -eq 0 ] && echo ok > mkd-$name.status || echo failure > mkd-$name.status
