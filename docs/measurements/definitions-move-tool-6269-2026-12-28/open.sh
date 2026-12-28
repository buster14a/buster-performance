#!/bin/bash
# open.sh BUSTER N...: each open pull request, merged over the trial's move, and merged first and moved afterwards. Both have to give the same tree.
# BUSTER's HEAD has the staged list, build/restructure is built, and refs/remotes/origin/pr-N are the pull requests' heads.
export here=$(cd "$(dirname "$0")" && pwd) W=$(realpath "$1") D=$(mktemp -d); export B=$W/build/restructure H=$(git -C "$1" rev-parse HEAD); shift
one() {
    n=$1; C=$D/$n; git clone -q -s --no-checkout "$(git -C $W rev-parse --path-format=absolute --git-common-dir)" $C; cd $C; git config user.name a; git config user.email a@a; git config core.hooksPath /dev/null
    git fetch -q origin refs/remotes/origin/pr-$n; P=$(git rev-parse FETCH_HEAD)
    move() { $B apply --staged . > $C.apply 2>&1 && python3 $here/hand.py > $C.hand 2>&1 && git add -A; }
    git checkout -q -f --detach $H && move || { echo "$n: the trial itself fails"; return; }
    git commit -qm trial; T=$(git rev-parse HEAD)
    git checkout -q -f --detach $P; if git merge -q --no-edit $H > /dev/null 2>&1; then clean=yes; move && way2=$(git write-tree); else clean=no; git merge --abort; fi
    git checkout -q -f --detach $P && git clean -fdq
    if $B merge $T > $C.merge 2>&1; then way1=$(git rev-parse HEAD^{tree}); else way1="exit $?"; fi
    if [ $clean = yes ] && [ "$way1" = "$way2" ]; then r="the same files"; elif [ $clean = yes ]; then r="DIFFERENT: $way1"; else r="conflicts with main itself; over the move: $(grep -c 'a conflict in' $C.merge) conflicts"; fi
    echo "$n: $r. $(grep -c '^new:' $C.merge) new names"
}
export -f one
printf '%s\n' "$@" | xargs -P 4 -I{} bash -c 'one {}'
