#!/usr/bin/env bash
# Function-like macros read where they are first used, on top of the units' files tree (mappop): mappop against lazy,
# at the default placement and at eight. Each step takes the lock for itself.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
./bp-build.sh lazy; tail -1 build-lazy.log
./bp-shifts.sh lazy; tail -1 shifts-lazy.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-lazy 12 files=mappop/build/compiler lazy=lazy/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("files@$s=shifts-mappop/compiler-$s" "lazy@$s=shifts-lazy/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-lazy 5 "${args[@]}"
mkdir -p tiny-lazy
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./bp-tiny.sh mappop/build/compiler tiny-lazy/files $PWD/tiny/im.c $PWD/tiny/e.c
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./bp-tiny.sh lazy/build/compiler tiny-lazy/lazy $PWD/tiny/im.c $PWD/tiny/e.c
echo done
} > measure-lazy.log 2>&1
