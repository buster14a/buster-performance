#!/usr/bin/env bash
# The fourth change as it goes (ids2: the grown tables populated, bytes 16 to 31 folded into the hash, the lexer's
# lookup to 80 bytes) against the lazy macros' tree (lazy3), over eight placements.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("lazy@$s=shifts-lazy3/compiler-$s" "ids2@$s=shifts-ids2/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-final4 5 "${args[@]}"
mkdir -p tiny-final4
~/buster-fast-bench/exclusive.sh timeout -k 5 400 ./bp-tiny.sh lazy3/build/compiler tiny-final4/lazy $PWD/tiny/zy.c
echo done
} > measure-ids4.log 2>&1
