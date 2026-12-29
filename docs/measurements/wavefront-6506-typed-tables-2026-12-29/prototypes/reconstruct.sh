#!/bin/bash
# Extract source from an immutable Buster revision, from the Buster repository.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
arm=$1
root=$2
ref=5ee58bdf08ddb3f89b95ab3cfe75473d46cdc5a4
digest=7e9854f93076c6258387b17795a47ff5758ca0de17720f3c7481ee5e648b4154
case $arm in
    parent)
        ref=1c0dde194b39256dc6b379df161d38f92b5c9aca
        digest=fb9768b20e12e8f5b6fbeb5a18a95a7c56454eb5dd05b0294ecf3f6eaba1e006
        ;;
    qcheck|cyclea|controlcert|qmutant) ;;
    *) echo "unknown tree $arm" >&2; exit 1 ;;
esac
manifest_digest() {
    find src/buster/compiler src/tests/compiler/driver.c -type f -print0 |sort -z |xargs -0 sha256sum |sha256sum |cut -d' ' -f1
}
mkdir "$root"
git archive "$ref" src |tar -x -C "$root"
cd "$root"
sha=$(manifest_digest)
test "$sha" = "$digest"
if [[ $arm != parent && $arm != qcheck ]]; then
    git apply --check "$here/$arm.patch"
    git apply "$here/$arm.patch"
    sha=$(manifest_digest)
    case $arm in
        cyclea) digest=9eb46f47709ebb4de4de1cded72b842f3c074054cbcb517fa9fb4ca6834e1caa ;;
        controlcert) digest=208167cdc4f3fc95610b926450e91fb94e5e4a841c5aa1193ee0a12633be96a5 ;;
        qmutant) digest=90c56c53b9a121b9d350cf713f57a3e0d0b9c2677d5df2af87dcb1b62c6f33f0 ;;
    esac
    test "$sha" = "$digest"
fi
printf '%s\t%s\n' "$arm" "$sha"
