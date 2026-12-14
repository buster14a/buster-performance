#!/usr/bin/env bash
# The macro change's two parts apart, against #3943's tree (pr6): kept expansions for macros the engine met (kept),
# and the epoch's cached names cleared at its end (flags). Each step takes the lock for itself.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
for t in kept flags; do
    git -C repo worktree add --detach ../$t 1c43124ad >/dev/null 2>&1
    git -C $t -c user.name=x -c user.email=x@y am -q "$PWD"/pr6-series/0001-*.patch "$PWD"/pr6-series/0002-*.patch "$PWD"/pr6-series/0003-*.patch
    git -C $t apply "$PWD"/$t-only.patch && git -C $t diff --stat
done
./bp-build.sh kept; tail -1 build-kept.log
./bp-build.sh flags; tail -1 build-flags.log
./bp-shifts.sh kept; tail -1 shifts-kept.log
./bp-shifts.sh flags; tail -1 shifts-flags.log
for t in kept flags; do
    args=()
    for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("pr6@$s=shifts-pr6/compiler-$s" "$t@$s=shifts-$t/compiler-$s"); done
    ~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-$t 5 "${args[@]}"
done
echo done
} > measure-ablate.log 2>&1
