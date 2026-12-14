#!/usr/bin/env bash
# The identifier table's growth by blocks (grow), and with the lexer's slots fetched ahead (both), against main at
# 9180aa77e (main6). Each step takes the lock for itself.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
for t in grow both; do
    git -C repo worktree add --detach ../$t 9180aa77e >/dev/null 2>&1
    git -C $t apply ../$t-src.patch && git -C $t diff --stat
done
./bp-build.sh grow; tail -1 build-grow.log
./bp-build.sh both; tail -1 build-both.log
./bp-shifts.sh grow; tail -1 shifts-grow.log
./bp-shifts.sh both; tail -1 shifts-both.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-grow 12 main=main6/build/compiler grow=grow/build/compiler both=both/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("main@$s=shifts-main6/compiler-$s" "grow@$s=shifts-grow/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-grow 5 "${args[@]}"
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("main@$s=shifts-main6/compiler-$s" "both@$s=shifts-both/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-both 5 "${args[@]}"
echo done
} > measure-grow.log 2>&1
