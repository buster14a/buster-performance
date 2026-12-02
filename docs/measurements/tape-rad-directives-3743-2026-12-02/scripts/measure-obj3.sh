#!/usr/bin/env bash
# Lazy object-like macros in system headers (obj30) on top of #3943 merged with main d23342429, the kept expansions and
# the plain plan uses (n10), against n10: eight placements. Each step locks alone.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../obj30 d23342429 >/dev/null 2>&1
git -C obj30 apply "$PWD"/m10.patch && git -C obj30 apply "$PWD"/n10.patch && git -C obj30 apply "$PWD"/obj3-src.patch && git -C obj30 diff --stat | tail -1
./bp-build.sh obj30; tail -1 build-obj30.log
# (n10's placements are built)
./bp-shifts.sh obj30; tail -1 shifts-obj30.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("n10@$s=shifts-n10/compiler-$s" "obj3@$s=shifts-obj30/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-obj3 5 "${args[@]}"
echo done
} > measure-obj3.log 2>&1
