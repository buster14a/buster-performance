#!/usr/bin/env bash
# Names' slots fetched eight names ahead in the lexer (ahead) against main at 9180aa77e (main6).
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
./bp-build.sh main6; tail -1 build-main6.log
./bp-build.sh ahead; tail -1 build-ahead.log
./bp-shifts.sh main6; tail -1 shifts-main6.log
./bp-shifts.sh ahead; tail -1 shifts-ahead.log
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh ab-ahead 12 main=main6/build/compiler ahead=ahead/build/compiler
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("main@$s=shifts-main6/compiler-$s" "ahead@$s=shifts-ahead/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-ahead 5 "${args[@]}"
mkdir -p tiny-ahead
~/buster-fast-bench/exclusive.sh timeout -k 5 400 ./bp-tiny.sh main6/build/compiler tiny-ahead/main $PWD/tiny/zy.c $PWD/tiny/im.c $PWD/tiny/e.c
~/buster-fast-bench/exclusive.sh timeout -k 5 400 ./bp-tiny.sh ahead/build/compiler tiny-ahead/ahead $PWD/tiny/zy.c $PWD/tiny/im.c $PWD/tiny/e.c
echo done
} > measure-ahead.log 2>&1
