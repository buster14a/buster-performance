#!/usr/bin/env bash
# The table entries' change on the merged tree: the fix tree (scaf) against it (k7m), at the default placement and
# at eight. Each step takes the lock for itself.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
./bp-build.sh k7m; tail -1 build-k7m.log
./bp-shifts.sh scaf; tail -1 shifts-scaf.log
./bp-shifts.sh k7m; tail -1 shifts-k7m.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-k7m 15 fix=scaf/build/compiler k7=k7m/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("fix@$s=shifts-scaf/compiler-$s" "k7@$s=shifts-k7m/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-k7m 5 "${args[@]}"
echo done
} > remeasure-k7m.log 2>&1
