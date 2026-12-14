#!/usr/bin/env bash
# A plan's plain use (front_plan_use_plain) on top of the kept expansions (kept), against kept. Each step locks alone.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../plan 1c43124ad >/dev/null 2>&1
git -C plan -c user.name=x -c user.email=x@y am -q "$PWD"/pr6-series/0001-*.patch "$PWD"/pr6-series/0002-*.patch "$PWD"/pr6-series/0003-*.patch
git -C plan apply "$PWD"/kept-only.patch && git -C plan apply "$PWD"/plan-src.patch && git -C plan diff --stat
./bp-build.sh plan; tail -1 build-plan.log
./bp-shifts.sh plan; tail -1 shifts-plan.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("kept@$s=shifts-kept/compiler-$s" "plan@$s=shifts-plan/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-plan 5 "${args[@]}"
mkdir -p tiny-plan
~/buster-fast-bench/exclusive.sh timeout -k 5 400 ./bp-tiny.sh kept/build/compiler tiny-plan/kept $PWD/tiny/zy.c
~/buster-fast-bench/exclusive.sh timeout -k 5 400 ./bp-tiny.sh plan/build/compiler tiny-plan/plan $PWD/tiny/zy.c
echo done
} > measure-plan.log 2>&1
