#!/usr/bin/env bash
# The #defines by class (lazy, simple, read at once in a system header or a user one, with a comment or without) and the engine census on the pull request's tree (final1.patch with census9.patch): by macro, the engine's entries
# from the text and their ticks, the trials, the substitutions; and the front's clock by activity. Each RAD unit once.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../census9 dbfdcc07e >/dev/null 2>&1
git -C census9 apply "$PWD"/zyd/final1.patch && git -C census9 apply "$PWD"/zyd/census9.patch && git -C census9 diff --stat | tail -1
./bp-build.sh census9; tail -1 build-census9.log
kit=$PWD/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
mkdir -p census9-out
for unit in "${rad_units[@]}" zydis_only; do
    name=$(basename $unit)
    ( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 ~/buster-fast-bench/3743-claude-rad/census9/build/compiler "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-census9.o 2> ~/buster-fast-bench/3743-claude-rad/census9-out/$name.txt )
    echo "$name: $(grep -c . census9-out/$name.txt) lines"
done
rm -f /dev/shm/3743-census9.o
echo done
} > measure-census9.log 2>&1
