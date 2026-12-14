#!/usr/bin/env bash
# The file infos found by their paths' hashes (info0), on top of #3946's tree (obj40), against obj40: eight placements.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../info0 d23342429 >/dev/null 2>&1
git -C info0 apply "$PWD"/m10.patch && git -C info0 apply "$PWD"/n10.patch && git -C info0 apply "$PWD"/obj4-src.patch && git -C info0 apply "$PWD"/info-src.patch && git -C info0 diff --stat | tail -1
./bp-build.sh info0; tail -1 build-info0.log
./bp-shifts.sh info0; tail -1 shifts-info0.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("obj4@$s=shifts-obj40/compiler-$s" "info@$s=shifts-info0/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-info 5 "${args[@]}"
echo done
} > measure-info.log 2>&1
