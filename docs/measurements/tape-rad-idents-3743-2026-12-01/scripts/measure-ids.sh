#!/usr/bin/env bash
# The identifier table's grown pages populated in one call, on top of the lazy macros' tree (lazy3): lazy3 against
# ids, at the default placement and at eight, and the <immintrin.h> unit. Each step takes the lock for itself.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
./bp-build.sh ids; tail -1 build-ids.log
./bp-shifts.sh ids; tail -1 shifts-ids.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-ids 12 lazy=lazy3/build/compiler ids=ids/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("lazy@$s=shifts-lazy3/compiler-$s" "ids@$s=shifts-ids/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-ids 5 "${args[@]}"
mkdir -p tiny-ids
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./bp-tiny.sh lazy3/build/compiler tiny-ids/lazy $PWD/tiny/im.c $PWD/tiny/e.c
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./bp-tiny.sh ids/build/compiler tiny-ids/ids $PWD/tiny/im.c $PWD/tiny/e.c
echo done
} > measure-ids.log 2>&1
