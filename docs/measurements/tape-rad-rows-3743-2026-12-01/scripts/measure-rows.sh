#!/usr/bin/env bash
# A static struct's run of one-token entries (rows) against main at 18f6be70c (main5): the default placement, eight
# placements, and Zydis alone.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
./bp-build.sh main5; tail -1 build-main5.log
./bp-build.sh rows; tail -1 build-rows.log
./bp-shifts.sh main5; tail -1 shifts-main5.log
./bp-shifts.sh rows; tail -1 shifts-rows.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-rows 12 main=main5/build/compiler rows=rows/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("main@$s=shifts-main5/compiler-$s" "rows@$s=shifts-rows/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-rows 5 "${args[@]}"
mkdir -p tiny-rows
~/buster-fast-bench/exclusive.sh timeout -k 5 400 ./bp-tiny.sh main5/build/compiler tiny-rows/main $PWD/tiny/zy.c
~/buster-fast-bench/exclusive.sh timeout -k 5 400 ./bp-tiny.sh rows/build/compiler tiny-rows/rows $PWD/tiny/zy.c
echo done
} > measure-rows.log 2>&1
