#!/usr/bin/env bash
# The session's whole: main at 76a77abcd with #3883's fixes alone (fixonly) against the same base with #3883, #3900,
# #3904, #3911 and the identifier table's change (ids2), at the default placement and at eight, and the small units.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
./bp-build.sh fixonly; tail -1 build-fixonly.log
./bp-shifts.sh fixonly; tail -1 shifts-fixonly.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-total 12 fix=fixonly/build/compiler all=ids2/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("fix@$s=shifts-fixonly/compiler-$s" "all@$s=shifts-ids2/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-total 5 "${args[@]}"
mkdir -p tiny-total
~/buster-fast-bench/exclusive.sh timeout -k 5 400 ./bp-tiny.sh fixonly/build/compiler tiny-total/fix $PWD/tiny/zy.c $PWD/tiny/im.c
echo done
} > measure-total.log 2>&1
