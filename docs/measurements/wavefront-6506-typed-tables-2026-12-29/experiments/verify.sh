#!/bin/bash
# Check every edge and compiler digest in arms.tsv using a single temporary tree.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
root=$(mktemp -d "${TMPDIR:-/tmp}/6506-graph.XXXXXX")
base=1c0dde194b39256dc6b379df161d38f92b5c9aca
declare -A patch digest children
while IFS=$'\t' read -r name original file sha; do
    if [[ $name == name ]]; then
        continue
    fi
    [[ $name =~ ^[A-Za-z0-9_-]+$ && ! -v patch[$name] ]]
    if [[ $name != parent ]]; then
        [[ -v patch[$original] && $file == "$name.patch" ]]
        children[$original]+=" $name"
    fi
    patch[$name]=$file
    digest[$name]=$sha
done <"$here/arms.tsv"
git archive "$base" src/buster/compiler src/tests/compiler/driver.c |tar -x -C "$root"
cd "$root"
visit() {
    local arm=$1 child sha
    sha=$(find src/buster/compiler src/tests/compiler/driver.c -type f -print0 |sort -z |xargs -0 sha256sum |sha256sum |cut -d' ' -f1)
    printf '%s\t%s\n' "$arm" "$sha"
    test "$sha" = "${digest[$arm]}"
    for child in ${children[$arm]-}; do
        git apply --check "$here/${patch[$child]}"
        git apply "$here/${patch[$child]}"
        visit "$child"
        git apply -R "$here/${patch[$child]}"
    done
}
visit parent
