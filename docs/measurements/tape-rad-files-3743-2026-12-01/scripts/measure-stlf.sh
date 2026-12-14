#!/usr/bin/env bash
# The store-forwarding change on top of the mapped files' tree (mappop): mappop against stlf, at the default placement
# and at eight. Each step takes the lock for itself.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
./bp-build.sh stlf; tail -1 build-stlf.log
./bp-shifts.sh mappop; tail -1 shifts-mappop.log
./bp-shifts.sh stlf; tail -1 shifts-stlf.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-stlf 12 pop=mappop/build/compiler stlf=stlf/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("pop@$s=shifts-mappop/compiler-$s" "stlf@$s=shifts-stlf/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-stlf 5 "${args[@]}"
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./bp-annotate.sh stlf/build/compiler raddbg/raddbg_main tape_cc_init_store annotate-stlf-init-store.txt
echo done
} > measure-stlf.log 2>&1
