#!/usr/bin/env bash
# The fold by two independent 16-byte masked loads (ids3) against one 32-byte load and an extract (ids2).
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
./bp-build.sh ids3; tail -1 build-ids3.log
./bp-shifts.sh ids3; tail -1 shifts-ids3.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-ids3 12 ids2=ids2/build/compiler ids3=ids3/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("ids2@$s=shifts-ids2/compiler-$s" "ids3@$s=shifts-ids3/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-ids3 5 "${args[@]}"
mkdir -p tiny-ids3
~/buster-fast-bench/exclusive.sh timeout -k 5 400 ./bp-tiny.sh ids3/build/compiler tiny-ids3/ids3 $PWD/tiny/zy.c $PWD/tiny/im.c $PWD/tiny/e.c
echo done
} > measure-ids3.log 2>&1
