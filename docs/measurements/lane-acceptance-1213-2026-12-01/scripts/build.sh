#!/usr/bin/env bash
# usage: build.sh TREE...  each tree's Release build in its own hold of the lock; the compiler copied to bin/TREE.
set -u
D=$HOME/buster-fast-bench/1213-claude
export EXCLUSIVE_OWNER=claude-1213 EXCLUSIVE_TITLE="#1213: #3541's eight-lane acceptance" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1213
for T in "$@"; do
    cd $D/$T
    timeout 7200 ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > $D/build-$T.log 2>&1
    s=$?
    echo "build exit $s" >> $D/build-$T.log
    if [ $s -eq 0 ]; then cp build/compiler $D/bin/$T; fi
    echo "$T $s $(date -u +%FT%TZ)" >> $D/build.done
done
