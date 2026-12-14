#!/usr/bin/env bash
# The file-access change (second form) on top of the table entries' tree: k7m against files2, at the default
# placement and at eight. Each step takes the lock for itself.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
./bp-build.sh files2; tail -1 build-files2.log
./bp-shifts.sh files2; tail -1 shifts-files2.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-files2 15 k7=k7m/build/compiler files=files2/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("k7@$s=shifts-k7m/compiler-$s" "files@$s=shifts-files2/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-files2 5 "${args[@]}"
echo done
} > measure-files2.log 2>&1
