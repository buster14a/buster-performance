#!/usr/bin/env bash
# A directive's name by a perfect hash (dname0), on top of the path table (info0), against info0: eight placements.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../dname0 d23342429 >/dev/null 2>&1
git -C dname0 apply "$PWD"/m10.patch && git -C dname0 apply "$PWD"/n10.patch && git -C dname0 apply "$PWD"/obj4-src.patch && git -C dname0 apply "$PWD"/info-src.patch && git -C dname0 apply "$PWD"/dname-src.patch && git -C dname0 diff --stat | tail -1
./bp-build.sh dname0; tail -1 build-dname0.log
./bp-shifts.sh dname0; tail -1 shifts-dname0.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("info@$s=shifts-info0/compiler-$s" "dname@$s=shifts-dname0/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-dname 5 "${args[@]}"
echo done
} > measure-dname.log 2>&1
