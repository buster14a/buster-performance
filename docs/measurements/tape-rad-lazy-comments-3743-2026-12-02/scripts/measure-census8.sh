#!/usr/bin/env bash
# The #defines by class (lazy, simple, read at once in a system header or a user one, with a comment or without) and the engine census on the pull request's tree (final1.patch with census8.patch): by macro, the engine's entries
# from the text and their ticks, the trials, the substitutions; and the front's clock by activity. Each RAD unit once.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../census8 dbfdcc07e >/dev/null 2>&1
git -C census8 apply "$PWD"/zyd/final1.patch && git -C census8 apply "$PWD"/zyd/census8.patch && git -C census8 diff --stat | tail -1
./bp-build.sh census8; tail -1 build-census8.log
kit=$PWD/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
mkdir -p census8-out
for unit in "${rad_units[@]}" zydis_only; do
    name=$(basename $unit)
    ( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 ~/buster-fast-bench/3743-claude-rad/census8/build/compiler "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-census8.o 2> ~/buster-fast-bench/3743-claude-rad/census8-out/$name.txt )
    echo "$name: $(grep -c . census8-out/$name.txt) lines"
done
rm -f /dev/shm/3743-census8.o
echo done
} > measure-census8.log 2>&1
