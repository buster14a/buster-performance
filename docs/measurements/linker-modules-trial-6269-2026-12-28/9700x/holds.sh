#!/bin/bash
# holds.sh: the trial's builds, each set in a hold of its own (under two minutes), one after another
cd "$(dirname "$0")" || exit 1
export EXCLUSIVE_OWNER=claude-6269 EXCLUSIVE_TITLE="Mod 4 design trial: builds of the linker as modules" EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/6269"
[ -d today ] || { mkdir today tree && tar -xf today.tar -C today && tar -xf tree.tar -C tree; } || exit 1
clang -O2 irstep.c -o irstep || exit 1
for hold in "develop 0" "edits 0" "big 0" "tests 0" "develop 1" "edits 1" "big 1" "release 0" "release 1"; do
    echo "$(date -u +%H:%M:%S) $hold waits"
    ~/buster-fast-bench/exclusive.sh timeout 170 python3 -I trial.py $hold || { echo "$hold failed"; exit 1; }
    echo "$(date -u +%H:%M:%S) $hold done"
done
echo finished
