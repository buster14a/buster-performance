#!/bin/bash
# #1432 / PR 4285: c074's measure-tier1-rows nested as a /bench group nests it (time-runs -> sh -> measure-tier1-rows ->
# lexer program counting itself), with the collector counting and with --uncounted. Built from the PR's head in its own
# clone; the build and each mode hold the lock for themselves alone.
set -u
D=~/buster-fast-bench/1432-claude-bisect
cd "$D"
[ -d pr-src ] || git clone -q --shared src pr-src
cd pr-src
git fetch -q https://github.com/buster14a/buster claude/serene-allen-0q2i6f || exit 1
git checkout -q --detach FETCH_HEAD || exit 1
echo "head $(git rev-parse HEAD)"
[ "$(git rev-parse HEAD)" = "$1" ] || { echo "AB head is not $1"; exit 1; }
export EXCLUSIVE_OWNER=claude-1432 EXCLUSIVE_TITLE="1432: c074 under time-runs with and without --uncounted" \
    EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4285
~/buster-fast-bench/exclusive.sh ./build.sh --config Release > "$D/build-pr.log" 2>&1
status=$?
echo "BUILD exit $status"
[ $status -eq 0 ] || exit 1
for mode in counted uncounted
do
    flag=""
    [ "$mode" = uncounted ] && flag=--uncounted
    work=$(mktemp -d "$D/c074.XXXXXX")
    inner="./build/compiler measure-tier1-rows --runs 3 --clang clang --march znver5 --lexer src/buster/compiler/c_lexer.c --directory $work >> $D/c074-$mode-rows.txt 2>&1"
    : > "$D/c074-$mode-rows.txt"
    ~/buster-fast-bench/exclusive.sh taskset -c 2 ./build/compiler time-runs $flag --runs 1 --warmups 1 --executable /bin/sh --list -c "$inner" \
        > "$D/c074-$mode-timing.txt" 2>&1
    echo "MODE $mode exit $? failed-rows $(grep -c 'FAILED' "$D/c074-$mode-rows.txt") $(grep -h '^time-runs: done' "$D/c074-$mode-timing.txt")"
    grep -h 'lexer' "$D/c074-$mode-rows.txt" | grep -E 'warm-up 1 |FAILED' | head -8
    rm -rf "$work"
done
echo "AB DONE"
