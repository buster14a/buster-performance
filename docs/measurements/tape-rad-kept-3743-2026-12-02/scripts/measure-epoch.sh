#!/usr/bin/env bash
# Kept expansions for macros the engine met, and the epoch's cached names cleared at its end (epoch), against the pull
# request #3943's tree (pr6, 1c43124ad with its three commits). Each step takes the lock for itself.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../epoch 1c43124ad >/dev/null 2>&1
git -C epoch -c user.name=x -c user.email=x@y am -q "$PWD"/pr6-series/*.patch && git -C epoch apply "$PWD"/epoch-src.patch && git -C epoch diff --stat && git -C epoch log --oneline -1
./bp-build.sh epoch; tail -1 build-epoch.log
./bp-shifts.sh pr6; tail -1 shifts-pr6.log
./bp-shifts.sh epoch; tail -1 shifts-epoch.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-epoch 12 pr6=pr6/build/compiler epoch=epoch/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("pr6@$s=shifts-pr6/compiler-$s" "epoch@$s=shifts-epoch/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-epoch 5 "${args[@]}"
echo done
} > measure-epoch.log 2>&1
