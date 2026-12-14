#!/usr/bin/env bash
# The identifier hash folding a name's bytes 16 to 31 and the lexer's lookup to 80 bytes, on top of the populated
# grown tables (ids): lazy3, ids and ids2 at the default placement; ids against ids2 at eight; Zydis alone.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
./bp-build.sh ids2; tail -1 build-ids2.log
./bp-shifts.sh ids2; tail -1 shifts-ids2.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-ids2 12 lazy=lazy3/build/compiler ids=ids/build/compiler ids2=ids2/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("ids@$s=shifts-ids/compiler-$s" "ids2@$s=shifts-ids2/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-ids2 5 "${args[@]}"
mkdir -p tiny-ids2
~/buster-fast-bench/exclusive.sh timeout -k 5 400 ./bp-tiny.sh ids/build/compiler tiny-ids2/ids $PWD/tiny/zy.c $PWD/tiny/im.c $PWD/tiny/e.c
~/buster-fast-bench/exclusive.sh timeout -k 5 400 ./bp-tiny.sh ids2/build/compiler tiny-ids2/ids2 $PWD/tiny/zy.c $PWD/tiny/im.c $PWD/tiny/e.c
echo done
} > measure-ids2.log 2>&1
