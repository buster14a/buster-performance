#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Reconstruct the measured commits off-line without importing into the input repository.
set -euo pipefail
export LC_ALL=C GIT_NO_LAZY_FETCH=1 GIT_NO_REPLACE_OBJECTS=1
if [[ $# != 2 ]]; then
    echo "usage: bash sources/restore.sh LOCAL_BUSTER_GIT_REPOSITORY NEW_BARE_DIRECTORY" >&2
    exit 2
fi
s=$(cd "$(dirname "$0")" && pwd -P)
r=$(dirname "$s")
repo=$(realpath -e -- "$1")
dest=$(realpath -m -- "$2")
unset GIT_DIR GIT_INDEX_FILE GIT_WORK_TREE GIT_COMMON_DIR GIT_OBJECT_DIRECTORY
objects=$(git -C "$repo" rev-parse --path-format=absolute --git-path objects)
mkdir -- "$dest"
git init -q --bare "$dest"
printf '%s\n' "$objects" > "$dest/objects/info/alternates"
scratch_git() { git -c protocol.allow=never --git-dir="$dest" "$@"; }

n=0
while IFS=$'\t' read -r rev parent tree; do
    if [[ $rev == revision ]]; then continue; fi
    id=${rev:0:9}
    scratch_git read-tree "$parent"
    scratch_git apply --cached --unidiff-zero --whitespace=nowarn "$s/$id.patch"
    [[ $(scratch_git write-tree) == "$tree" ]]
    [[ $(scratch_git hash-object -t commit -w "$s/$id.commit") == "$rev" ]]
    [[ $(scratch_git rev-parse "$rev^") == "$parent" ]]
    [[ $(scratch_git rev-parse "$rev^{tree}") == "$tree" ]]
    scratch_git update-ref "refs/heads/reconstructed/$id" "$rev"
    printf 'PASS %s tree %s\n' "$id" "$tree"
    ((++n))
done < "$s/objects.tsv"
[[ $n == 12 ]]
scratch_git symbolic-ref HEAD refs/heads/reconstructed/e1ac7d45c

# Regenerate every original combined diff too, including the three side experiments.
n=0
for receipt in "$r/checks/patch.txt" "$r"/{merged,merged/final,frontend}/checks/*-patch.txt \
               "$r"/{,merged/,merged/final/}members/patch.txt; do
    a=$(awk '$1=="base"{print $2}' "$receipt")
    b=$(awk '$1=="head"{print $2}' "$receipt")
    read -r digest file < <(tail -1 "$receipt")
    actual=$(scratch_git diff --no-ext-diff --binary --full-index "$a" "$b" -- | sha256sum | cut -c1-64)
    [[ $actual == "$digest" ]] || { echo "wrong patch $file" >&2; exit 1; }
    printf 'PASS %s %s\n' "$digest" "$file"
    ((++n))
done
[[ $n == 13 ]]
