#!/usr/bin/env bash
# obj4 without front_macro_add inlined (obj50), against obj4 (obj40): the inlining measured on its own, eight
# placements. Each step locks alone.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -q '^done' measure-obj4.log 2>/dev/null; do sleep 20; done
git -C repo worktree add --detach ../obj50 d23342429 >/dev/null 2>&1
git -C obj50 apply "$PWD"/m10.patch && git -C obj50 apply "$PWD"/n10.patch && git -C obj50 apply "$PWD"/obj5-src.patch && git -C obj50 diff --stat | tail -1
./bp-build.sh obj50; tail -1 build-obj50.log
./bp-shifts.sh obj50; tail -1 shifts-obj50.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("obj4@$s=shifts-obj40/compiler-$s" "obj5@$s=shifts-obj50/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-obj5 5 "${args[@]}"
echo done
} > measure-obj5.log 2>&1
