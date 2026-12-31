#!/bin/bash
# redo.sh TREE BASE: puts buster#7014 on BASE, a newer main that has changed the linker: the tool's move made anew on BASE as one commit, and everything that was
# done by hand behind the old move as a second one, by a three-way merge over the old move's commit. TREE is a checkout of the pull request's branch with nothing
# changed; it ends detached at the result. If only other files have changed, `git merge BASE` gives the same tree, which `git diff` between the two shows.
[ $# = 2 ] || { sed -n '2,5p' "$0"; exit 2; }
cd "$1" || exit 1; [ -z "$(git status --porcelain)" ] || { echo "the tree has changes"; exit 1; }
base=$(git rev-parse "$2^{commit}") && tip=$(git rev-parse HEAD) || exit 1
move=$(git log --format=%H --grep="^The linker's definitions go to their modules" -1); [ -n "$move" ] || { echo "no commit of the move"; exit 1; }
tool=$(mktemp); clang -std=c17 -O2 src/buster/tools/ci/restructure.c -o $tool || exit 1
git checkout -q --detach $base && $tool apply --staged . | tail -1 && git add -A && git log -1 --format=%B $move | git commit -q -F - || { echo "the move doesn't go through: the list needs the new names (restructure.linker.names)"; exit 1; }
new=$(git rev-parse HEAD); out=$(git merge-tree --write-tree --messages --merge-base=$move $new $tip); r=$?
echo "$out" | grep -i conflict; git read-tree --reset -u $(echo "$out" | head -1)
if [ $r = 0 ]; then git commit -q -F - <<X
What stands behind the linker's move, on $(git rev-parse --short $base) (#6269)
X
echo "done: $(git log -1 --format='%h, tree %T')"; else echo "solve the conflicts, then git add and git commit"; fi
rm -f $tool
