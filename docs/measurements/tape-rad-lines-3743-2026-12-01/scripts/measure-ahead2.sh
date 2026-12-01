#!/usr/bin/env bash
# Names' slots fetched a block of sixteen at a time (ahead2) against main at 9180aa77e (main6).
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
./bp-build.sh ahead2; tail -1 build-ahead2.log
./bp-shifts.sh ahead2; tail -1 shifts-ahead2.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-ahead2 12 main=main6/build/compiler ahead2=ahead2/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("main@$s=shifts-main6/compiler-$s" "ahead2@$s=shifts-ahead2/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-ahead2 5 "${args[@]}"
mkdir -p tiny-ahead2
~/buster-fast-bench/exclusive.sh timeout -k 5 400 ./bp-tiny.sh ahead2/build/compiler tiny-ahead2/ahead2 $PWD/tiny/zy.c $PWD/tiny/im.c $PWD/tiny/e.c
echo done
} > measure-ahead2.log 2>&1
