#!/bin/bash
# open.sh BUSTER HEAD MAIN N...: brings each open pull request over Mod 4b in two ways, which have to give the same tree:
#   1. `restructure merge HEAD` on the branch, as its session will do it.
#   2. MAIN merged into the branch before the move, the tool's move after it, and then 4b's later commits.
# A branch that conflicts with MAIN itself can't take the second way. Its conflicts over the move have to be the ones with MAIN:
# the text of each one, both sides of it, as often as there, whichever file the move has put it in. A branch that conflicts with
# 4b's later commits, and not with MAIN, has to do so in the same texts both ways, with every other file the same: then that is the two branches' own edits, and not
# the move, but it still is a conflict that 3b brings. The exit status is 0 only if every branch gives the same files, or MAIN's conflicts.
# Each line also says what happens if that branch lands before 4b: which files a plain merge of the two leaves in conflict, but for those that
# conflict with MAIN already. That doesn't change the exit status, since whoever comes second has to solve it. The two answers can differ: the tool
# puts an #include of os_names.h into engine.h by itself, so there it merges what a plain merge can't (#6689).
# BUSTER has build/restructure of HEAD, MAIN is the revision of main that HEAD contains, and refs/remotes/origin/pr-N are the pull requests' heads.
export W=$(realpath "$1") D=$(mktemp -d); export B=$W/build/restructure H=$(git -C "$1" rev-parse "$2") M=$(git -C "$1" rev-parse "$3"); shift 3
trap 'rm -rf "$D"' EXIT
export MOVE=$(git -C $W log --no-merges --format=%H -1 --grep="^The linker's definitions go to their modules" $H)
export NAMES=$(git -C $W rev-parse $MOVE^)
fresh() { git clone -q -s --no-checkout "$(git -C $W rev-parse --path-format=absolute --git-common-dir)" $1; cd $1; git config user.name a; git config user.email a@a; git config core.hooksPath /dev/null; }
# The conflicts in the working tree, a line for each: a hash of its text without the markers' labels. A file that one side has deleted has no markers.
conflicts() {
    git diff --name-only --diff-filter=U -z | sort -z -u | while IFS= read -r -d '' f; do
        if [ -f "$f" ] && grep -q '^<<<<<<< ' "$f"; then
            awk '/^<<<<<<< / { on = 1; text = "" } on { line = $0; if (line ~ /^(<<<<<<<|>>>>>>>|\|\|\|\|\|\|\|) /) line = substr(line, 1, 7); text = text line "\n" } /^>>>>>>> / { on = 0; n = split(text, l, "\n"); out = ""; for (i = 1; i < n; i++) out = out l[i] "\036"; print out }' "$f"
        else echo "no text to compare in $(basename "$f"): $(git ls-files -u -- "$f" | cut -d' ' -f3 | cut -f1 | tr '\n' ' ')"; fi
    done | while IFS= read -r c; do printf '%s' "$c" | sha256sum | cut -c1-16; done | sort
}
# Every file without a conflict.
rest() { git ls-files -s | awk '$3 == 0'; }
export -f fresh conflicts rest
( fresh $D/base; git checkout -q -f --detach $NAMES; git merge -q --no-edit $M; $B apply --staged . > /dev/null; git add -A; git diff --cached $H -R > $D/later.patch )
one() {
    n=$1; C=$D/$n; fresh $C; git fetch -q origin refs/remotes/origin/pr-$n; P=$(git rev-parse FETCH_HEAD); way2=none good=0
    # Without the texts that the patch starts from, git can't merge a file that the branch has changed too.
    echo "$D/base/.git/objects" >> .git/objects/info/alternates; : > $C.second
    git checkout -q -f --detach $P
    if git merge -q --no-edit $M > /dev/null 2>&1; then
        clean=yes
        git merge -q --no-edit $NAMES > /dev/null 2>&1 && $B apply --staged . > $C.apply 2>&1 && git add -A && git commit -qm moved && { if git apply --3way --index $D/later.patch > $C.later 2>&1; then way2=$(git write-tree); else conflicts > $C.second; rest > $C.rest2; fi; }
    else clean=no; conflicts > $C.main; git merge --abort; fi
    git reset -q --hard; git checkout -q -f --detach $P && git clean -fdq
    : > $C.over
    if $B merge $H > $C.merge 2>&1; then way1=$(git rev-parse HEAD^{tree}); else way1="exit $?"; conflicts > $C.over; rest > $C.rest1; fi
    if [ $clean = yes ] && [ "$way1" = "$way2" ]; then r="the same files"
    elif [ $clean = yes ] && [ -s $C.second ] && cmp -s $C.second $C.over && cmp -s $C.rest1 $C.rest2; then r="$(wc -l < $C.second) CONFLICTS with 4b's later commits, the same both ways" good=1
    elif [ $clean = yes ]; then r="DIFFERENT: $way1 against $way2" good=1
    elif [ -s $C.main ] && cmp -s $C.main $C.over; then r="the same $(wc -l < $C.main) conflicts as with main"
    else r="OTHER CONFLICTS: $(comm -13 $C.main $C.over | wc -l) more than with main, $(comm -23 $C.main $C.over | wc -l) of main's missing" good=1; fi
    plain=$(comm -23 <(git merge-tree --write-tree --name-only --no-messages $H $P | tail -n +2 | sort) <(git merge-tree --write-tree --name-only --no-messages $M $P | tail -n +2 | sort) | tr '\n' ' ')
    [ -z "$plain" ] || r="$r. If it lands first, a conflict in $plain"
    echo "$n ${P:0:9}: $r. $(grep -c '^new:' $C.merge) new names $(grep -o 'a conflict in .*\|.*has no place.*' $C.merge | tr '\n' ' ')"
    return $good
}
export -f one
printf '%s\n' "$@" | xargs -P 3 -I{} bash -c 'one {}'
