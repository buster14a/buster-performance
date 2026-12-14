#!/usr/bin/env bash
# Line comments as a mask (lines), and with the identifier table's slots fetched ahead and grows by blocks (all), against
# main at 6297a6f08 (main7). Each step takes the lock for itself.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo fetch -q origin main
git -C repo worktree add --detach ../main7 6297a6f08 >/dev/null 2>&1
for t in lines all; do
    git -C repo worktree add --detach ../$t 6297a6f08 >/dev/null 2>&1
    git -C $t apply ../$t-src.patch && git -C $t diff --stat
done
./bp-build.sh main7; tail -1 build-main7.log
./bp-build.sh lines; tail -1 build-lines.log
./bp-build.sh all; tail -1 build-all.log
./bp-shifts.sh main7; tail -1 shifts-main7.log
./bp-shifts.sh lines; tail -1 shifts-lines.log
./bp-shifts.sh all; tail -1 shifts-all.log
for t in main7 lines all; do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./bp-synth.sh $t/build/compiler synth-$t
done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-lines 12 main=main7/build/compiler lines=lines/build/compiler all=all/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("main@$s=shifts-main7/compiler-$s" "lines@$s=shifts-lines/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-lines 5 "${args[@]}"
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("main@$s=shifts-main7/compiler-$s" "all@$s=shifts-all/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-all 5 "${args[@]}"
echo done
} > measure-lines.log 2>&1
