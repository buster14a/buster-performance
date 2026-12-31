#!/bin/bash
# Run in a Buster checkout containing the PR commits. Never modify that checkout.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
name=${1:?pass a name from sources.tsv}
out=${2:?pass a new output directory}
[[ "$name" =~ ^[a-z0-9]+$ ]]
read -r base patch digest < <(awk -v a="$name" '$1==a{print $2,$3,$4}' "$here/sources.tsv")
[[ "$base" =~ ^[0-9a-f]{40}$ && "$digest" =~ ^[0-9a-f]{64}$ ]]
mkdir "$out"
git archive "$base" src |tar -x -C "$out"
cd "$out"
if test "$patch" != -; then
    test "$patch" = "$name.patch"
    git apply --check "$here/$patch"
    git apply "$here/$patch"
fi
actual=$(find src/buster/compiler src/tests/compiler/driver.c -type f -print0 |sort -z |xargs -0 sha256sum |sha256sum |cut -d' ' -f1)
test "$actual" = "$digest"
printf '%s\t%s\n' "$name" "$actual"
