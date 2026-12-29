#!/bin/bash
# Reconstruct a driver from the public compiler parent and original experiment patches.
# Each patch is for comparison only. Rejected versions lack the final semantic guards.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
arm=$1
dir=$2
base=1c0dde194b39256dc6b379df161d38f92b5c9aca
declare -A from patch digest
while IFS=$'\t' read -r name original file sha; do
    if test "$name" != name; then
        from[$name]=$original
        patch[$name]=$file
        digest[$name]=$sha
    fi
done <"$here/arms.tsv"
chain=()
[[ "$arm" =~ ^[A-Za-z0-9_-]+$ ]]
while test "$arm" != -; do
    chain=("$arm" "${chain[@]}")
    arm=${from[$arm]}
    test "${#chain[@]}" -le "${#from[@]}"
done
mkdir "$dir"
git archive "$base" src |tar -x -C "$dir"
cd "$dir"
for step in "${chain[@]}"; do
    file=${patch[$step]}
    if test "$file" != -; then
        git apply --check "$here/$file"
        git apply "$here/$file"
    fi
    sha=$(find src/buster/compiler src/tests/compiler/driver.c -type f -print0 |sort -z |xargs -0 sha256sum |sha256sum |cut -d' ' -f1)
    test "$sha" = "${digest[$step]}"
    printf '%s\t%s\n' "$step" "$sha"
done
