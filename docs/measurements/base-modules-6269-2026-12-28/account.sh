#!/bin/bash
# account.sh BUSTER PARENT HEAD MODULES RESTRUCTURE: whether HEAD, which has merged PARENT, is PARENT with Mod 3b's move and nothing lost.
#   1. The move is made again on PARENT: 3b's list of names is merged with it, the tool moves the definitions, and 3b's later commits
#      are applied one after another. That has to give HEAD's tree, so no merge has added or lost anything. A file that a merge had to
#      resolve by hand is named, and may not be one that the tool moves.
#   2. Every definition of the files that 3b took apart is there again, once, where the list says, byte for byte, with PARENT as the
#      old tree: on the commit that makes the modules build with the tests in the account (their text is still the old one there,
#      but for three with a reason), and on HEAD without the tests, which have the framework around them by then.
# PARENT is the main that HEAD would be merged into. MODULES is modules.c linked with the pinned libclang 23.1.4, RESTRUCTURE is
# restructure.c, both of HEAD. CLANG names the pinned clang. The exit status is 0 only if the trees are the same and both accounts are.
set -euo pipefail
cd "$1"
modules=$(realpath "$4") tool=$(realpath "$5") work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
parent=$(git rev-parse "$2^{commit}") head=$(git rev-parse "$3^{commit}") builds=src/buster/tools/ci/modules-builds.txt
git merge-base --is-ancestor "$parent" "$head" || { echo "HEAD hasn't merged PARENT"; exit 1; }
moved=$(git log --no-merges --format=%H -1 --grep="^Move the base's definitions into modules" "$head")
if git merge-base --is-ancestor "$moved" "$parent"; then echo "PARENT has the move already"; exit 1; fi
fresh() { git clone -q -s --no-checkout "$(git rev-parse --path-format=absolute --git-common-dir)" "$work/$1"; git -C "$work/$1" config user.name a; git -C "$work/$1" config user.email a@a; git -C "$work/$1" config core.hooksPath /dev/null; }
for tree in parent redo built head; do fresh $tree; done
git -C "$work/parent" checkout -q --detach "$parent"; git -C "$work/head" checkout -q --detach "$head"
later=$(git rev-list --no-merges --reverse "$parent..$head" ^"$moved") first=
cd "$work/redo"
git checkout -q --detach "$moved^" && git merge -q --no-edit "$parent" > /dev/null
"$tool" apply --staged . > /dev/null && git add -A && git commit -qm "The move, made again"
touched=$(git diff --no-renames --name-only HEAD^ HEAD)
for commit in $later; do
    if ! git cherry-pick --allow-empty "$commit" > /dev/null 2>&1; then
        # PARENT has changed the same lines since, and a merge of it into the branch has resolved that by hand. Only for a file that the tool leaves alone
        # is HEAD's text taken, and it is named: the review has to have seen it. A definition that moves has no such way out.
        for file in $(git diff --name-only --diff-filter=U); do
            if grep -qxF -- "$file" <<< "$touched"; then echo "$(git log -1 --format='%h' "$commit") conflicts in $file, which the tool moves"; exit 1; fi
            git checkout -q "$head" -- "$file"; echo "Resolved by hand in a merge, and taken from HEAD: $file"
        done
        git -c core.editor=true cherry-pick --continue > /dev/null
    fi
    [ -n "$first" ] || { first=$(git rev-parse HEAD); git log -1 --format=%s | grep -q "^Make the base's modules build"; }
done
echo "The move again on $(git rev-parse --short "$parent"), and $(echo "$later" | wc -l) later commits on it: tree $(git rev-parse --short HEAD^{tree}), HEAD's $(git rev-parse --short "$head^{tree}")"
same=0; [ "$(git rev-parse HEAD^{tree})" = "$(git rev-parse "$head^{tree}")" ] || { same=1; git diff --stat "$head"; }
cd "$work/built" && git fetch -q "$work/redo" "$first" && git checkout -q --detach "$first"
tests="src/tests/arena.c src/tests/lane.c src/tests/exit_helper.c src/tests/cores.h src/tests/test.h src/tests/test.c src/tests/app/main.c"
(cat "$work/parent/$builds"; echo "outside src/tests/lane.c") > "$work/builds-old"
(cat "$work/built/$builds"; echo "outside $tests") > "$work/builds-new"
raw() { (cd "$work/$1" && "$modules" --builds "$2" raw) > "$work/$3"; }
raw parent "$work/builds-old" old-tests; raw built "$work/builds-new" new-tests; raw parent $builds old; raw head $builds new
echo "The commit that makes them build, tests included:"
"$tool" --names "$work/built/src/buster/tools/ci/restructure.names" account "$work/parent" "$work/old-tests" "$work/built" "$work/new-tests" || same=1
# The list without its part about the tests.
awk '/^# The tests of these three modules/ { skip = 1 } /^new src\/buster\/string.h/ { skip = 0 } /^new src\/tests\/test.h/ { skip = 1 } !skip' "$work/head/src/buster/tools/ci/restructure.names" > "$work/names"
echo "HEAD ($(git -C "$work/head" rev-parse --short HEAD)), the modules alone:"
"$tool" --names "$work/names" account "$work/parent" "$work/old" "$work/head" "$work/new" || same=1
exit $same
