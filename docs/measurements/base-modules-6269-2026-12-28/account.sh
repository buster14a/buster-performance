#!/bin/bash
# account.sh BUSTER HEAD MODULES RESTRUCTURE: whether every definition of the files that Mod 3b took apart is there again, once, where the list of names says, byte for byte.
#   1. On the commit that makes the moved modules build, with the tests in the account. Their text is still the old one there, but for three with a reason.
#   2. On HEAD, without the tests, which have the framework around them by then.
# MODULES is modules.c linked with the pinned libclang 23.1.4, RESTRUCTURE restructure.c, both of HEAD. CLANG names the pinned clang.
set -euo pipefail
cd "$1"
modules=$(realpath "$3") tool=$(realpath "$4") work=$(mktemp -d)
builds=src/buster/tools/ci/modules-builds.txt
built=$(git log --format=%H -1 --grep="^Make the base's modules build" "$2")
moved=$(git rev-parse "$built^") parent=$(git rev-parse "$built^^^")
for tree in parent built head; do
    case $tree in parent) at=$parent ;; built) at=$built ;; head) at=$(git rev-parse "$2") ;; esac
    git worktree add --quiet --detach "$work/$tree" "$at"
done
tests="src/tests/arena.c src/tests/lane.c src/tests/exit_helper.c src/tests/cores.h src/tests/test.h src/tests/test.c src/tests/app/main.c"
(cat "$work/parent/$builds"; echo "outside src/tests/lane.c") > "$work/builds-old"
(cat "$work/built/$builds"; echo "outside $tests") > "$work/builds-new"
raw() { (cd "$work/$1" && "$modules" --builds "$2" raw) > "$work/$3"; }
raw parent "$work/builds-old" old-tests; raw built "$work/builds-new" new-tests; raw parent $builds old; raw head $builds new
echo "The commit that makes them build ($(git rev-parse --short "$built")), tests included:"
"$tool" --names "$work/built/src/buster/tools/ci/restructure.names" account "$work/parent" "$work/old-tests" "$work/built" "$work/new-tests"
# The list without its part about the tests.
awk '/^# The tests of these three modules/ { skip = 1 } /^new src\/buster\/string.h/ { skip = 0 } /^new src\/tests\/test.h/ { skip = 1 } !skip' "$work/head/src/buster/tools/ci/restructure.names" > "$work/names"
echo "The head ($(git rev-parse --short "$2")), the modules alone:"
"$tool" --names "$work/names" account "$work/parent" "$work/old" "$work/head" "$work/new"
for tree in parent built head; do git worktree remove --force "$work/$tree"; done
