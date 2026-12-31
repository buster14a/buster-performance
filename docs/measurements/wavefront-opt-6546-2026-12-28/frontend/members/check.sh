#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Historical negative control only. Keep the unmodified prototype and the test source separate.
set -euo pipefail
export LC_ALL=C BUSTER_TOOLCHAIN=path GIT_NO_LAZY_FETCH=1 GIT_NO_REPLACE_OBJECTS=1
if [[ $# != 2 ]]; then
    echo "usage: bash frontend/members/check.sh LOCAL_BUSTER_GIT_REPOSITORY NEW_DIRECTORY" >&2
    exit 2
fi
root=$(cd "$(dirname "$0")" && pwd -P)
repo=$(realpath -e -- "$1")
out=$(realpath -m -- "$2")
rev=e1ac7d45ca1ba73c56f0ffa3cfbf064d7848eb41
mkdir -- "$out"
cd "$out"
git init -q --bare scratch.git
printf '%s\n' "$(git -C "$repo" rev-parse --path-format=absolute --git-path objects)" >scratch.git/objects/info/alternates
repo_git() { git -c protocol.allow=never --git-dir="$out/scratch.git" "$@"; }
repo_git read-tree "$rev"
repo_git apply --cached --unidiff-zero --whitespace=nowarn "$root/control.patch"
tree=$(repo_git write-tree)
[[ $tree == "$(cat "$root/tree.txt")" ]]
mkdir prototype control
repo_git archive "$rev" build.sh src cmake CMakeLists.txt |tar -C prototype -xf -
repo_git archive "$tree" src |tar -C control -xf -
mapfile -d '' -t host < <(cd prototype && BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
[[ ${#host[@]} -gt 3 ]]
cat > check.c <<'END'
#define main embedded_b1
#include "b1.c"
#undef main
int main(void) { return !b1_run_qualifiers(); }
END
for arm in negative head; do
    code=control
    if [[ $arm == negative ]]; then code=prototype; fi
    clang "${host[@]}" -std=c17 -O0 -fno-strict-aliasing -fsigned-char -ffp-contract=off \
        -Wall -Wextra -Werror -Wno-unused-function -I"$code/src" -Icontrol/src/tests/compiler/opt check.c -lm -o "$arm"
    status=0
    "./$arm" > "$arm.log" 2>&1 || status=$?
    if [[ $arm == negative ]]; then
        [[ $status == 1 ]]
        grep -q 'FAIL.*qualifiers.*late_member_unused' negative.log
    else
        [[ $status == 0 ]]
    fi
    cmp "$arm.log" "$root/$arm.log"
    echo "PASS $arm exit $status, log matched"
done
