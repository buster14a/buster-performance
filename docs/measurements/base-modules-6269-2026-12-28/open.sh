#!/bin/bash
# open.sh BUSTER HEAD MAIN N...: brings each open pull request over Mod 3b in two ways, which have to give the same tree:
#   1. `restructure merge HEAD` on the branch, as its session will do it.
#   2. MAIN merged into the branch before the move, the tool's move after it, and then 3b's later commits.
# BUSTER has build/restructure of HEAD, MAIN is the revision of main that HEAD contains, and refs/remotes/origin/pr-N are the pull requests' heads.
export W=$(realpath "$1") D=$(mktemp -d); export B=$W/build/restructure H=$(git -C "$1" rev-parse "$2") M=$(git -C "$1" rev-parse "$3"); shift 3
export MOVE=$(git -C $W log --format=%H -1 --grep="^Move the base's definitions into modules" $H)
export NAMES=$(git -C $W rev-parse $MOVE^)
fresh() { git clone -q -s --no-checkout "$(git -C $W rev-parse --path-format=absolute --git-common-dir)" $1; cd $1; git config user.name a; git config user.email a@a; git config core.hooksPath /dev/null; }
export -f fresh
( fresh $D/base; git checkout -q -f --detach $NAMES; git merge -q --no-edit $M; $B apply --staged . > /dev/null; git add -A; git diff --cached $H -R > $D/later.patch )
one() {
    n=$1; C=$D/$n; fresh $C; git fetch -q origin refs/remotes/origin/pr-$n; P=$(git rev-parse FETCH_HEAD); way2=none
    git checkout -q -f --detach $P; if git merge -q --no-edit $M > /dev/null 2>&1 && git merge -q --no-edit $NAMES > /dev/null 2>&1; then
        clean=yes; $B apply --staged . > $C.apply 2>&1 && git add -A && git commit -qm moved && git apply --3way --index $D/later.patch > $C.later 2>&1 && way2=$(git write-tree)
    else clean=no; git merge --abort; fi
    git reset -q --hard; git checkout -q -f --detach $P && git clean -fdq
    if $B merge $H > $C.merge 2>&1; then way1=$(git rev-parse HEAD^{tree}); else way1="exit $?"; fi
    if [ $clean = yes ] && [ "$way1" = "$way2" ]; then r="the same files"
    elif [ $clean = yes ]; then r="DIFFERENT: $way1 against $way2"
    else r="conflicts with main itself; over the move $(grep -c 'a conflict in' $C.merge)"; fi
    echo "$n: $r. $(grep -c '^new:' $C.merge) new names $(grep -o 'a conflict in .*\|.*has no place.*' $C.merge | tr '\n' ' ')"
}
export -f one
printf '%s\n' "$@" | xargs -P 3 -I{} bash -c 'one {}'
rm -rf "$D"
