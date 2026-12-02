#!/usr/bin/env bash
# The lazy #define's name 64 bytes a step, a directive's name by one compare and front_macro_add inlined (obj40), on
# top of the lazy object-like macros (obj30), against obj30: eight placements. Each step locks alone.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -q '^done' measure-obj3.log 2>/dev/null; do sleep 20; done
git -C repo worktree add --detach ../obj40 d23342429 >/dev/null 2>&1
git -C obj40 apply "$PWD"/m10.patch && git -C obj40 apply "$PWD"/n10.patch && git -C obj40 apply "$PWD"/obj4-src.patch && git -C obj40 diff --stat | tail -1
./bp-build.sh obj40; tail -1 build-obj40.log
./bp-shifts.sh obj40; tail -1 shifts-obj40.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("obj3@$s=shifts-obj30/compiler-$s" "obj4@$s=shifts-obj40/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-obj4 5 "${args[@]}"
echo done
} > measure-obj4.log 2>&1
