#!/usr/bin/env bash
# Function-like macros read where they are first used, on top of the units' files tree (mappop): mappop against lazy,
# at the default placement and at eight. Each step takes the lock for itself.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
./bp-build.sh lazy2; tail -1 build-lazy2.log
./bp-shifts.sh lazy2; tail -1 shifts-lazy2.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-lazy2 12 files=mappop/build/compiler lazy=lazy2/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("files@$s=shifts-mappop/compiler-$s" "lazy@$s=shifts-lazy2/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-lazy2 5 "${args[@]}"
mkdir -p tiny-lazy2
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./bp-tiny.sh mappop/build/compiler tiny-lazy2/files $PWD/tiny/im.c $PWD/tiny/e.c
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./bp-tiny.sh lazy2/build/compiler tiny-lazy2/lazy $PWD/tiny/im.c $PWD/tiny/e.c
echo done
} > measure-lazy2.log 2>&1
