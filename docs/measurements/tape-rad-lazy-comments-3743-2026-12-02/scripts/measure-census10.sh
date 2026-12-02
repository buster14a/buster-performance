#!/usr/bin/env bash
# The #defines by class on lc1 (#3952 with lazy lines that pass a block comment), with samples of the one-token simple
# class: lc1-src.patch with census10.patch.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../census10 dbfdcc07e >/dev/null 2>&1
git -C census10 checkout -q -- . && git -C census10 apply "$PWD"/zyd/lc1-src.patch && git -C census10 apply "$PWD"/zyd/census10.patch && git -C census10 diff --stat | tail -1
./bp-build.sh census10; tail -1 build-census10.log
kit=$PWD/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
mkdir -p census10-out
for unit in "${rad_units[@]}"; do
    name=$(basename $unit)
    ( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 ~/buster-fast-bench/3743-claude-rad/census10/build/compiler "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-census10.o 2> ~/buster-fast-bench/3743-claude-rad/census10-out/$name.txt )
done
rm -f /dev/shm/3743-census10.o
echo done
} > measure-census10.log 2>&1
