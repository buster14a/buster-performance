#!/usr/bin/env bash
# The engine's census on the pull request's tree (final1.patch with census7.patch): by macro, the engine's entries
# from the text and their ticks, the trials, the substitutions; and the front's clock by activity. Each RAD unit once.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../census7 dbfdcc07e >/dev/null 2>&1
git -C census7 apply "$PWD"/zyd/final1.patch && git -C census7 apply "$PWD"/zyd/census7.patch && git -C census7 diff --stat | tail -1
./bp-build.sh census7; tail -1 build-census7.log
kit=$PWD/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
mkdir -p census7-out
for unit in "${rad_units[@]}" zydis_only; do
    name=$(basename $unit)
    ( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 ~/buster-fast-bench/3743-claude-rad/census7/build/compiler "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-census7.o 2> ~/buster-fast-bench/3743-claude-rad/census7-out/$name.txt )
    echo "$name: $(grep -c . census7-out/$name.txt) lines"
done
rm -f /dev/shm/3743-census7.o
echo done
} > measure-census7.log 2>&1
