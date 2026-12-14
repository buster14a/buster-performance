#!/usr/bin/env bash
# The whole: the tree the speed-ups started from (fixonly: main 76a77abcd with #3883's fixes) against #3947's tree
# (dname0: main d23342429 with #3943, #3945, #3946 and #3947's commits), eight placements.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("start@$s=shifts-fixonly/compiler-$s" "now@$s=shifts-dname0/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-whole 5 "${args[@]}"
echo done
} > measure-whole.log 2>&1
