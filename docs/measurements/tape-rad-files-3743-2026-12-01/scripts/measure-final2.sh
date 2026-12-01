#!/usr/bin/env bash
# The second pull request as it goes (the listing and the mapped files: the mappop tree) against the table entries'
# tree (k7m), at the default placement and at eight. Each step takes the lock for itself.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-final2 12 k7=k7m/build/compiler files=mappop/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("k7@$s=shifts-k7m/compiler-$s" "files@$s=shifts-mappop/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-final2 5 "${args[@]}"
echo done
} > measure-final2.log 2>&1
