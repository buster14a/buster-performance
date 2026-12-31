#!/bin/bash
# Rebuild source trees one at a time to keep disk usage constant.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/6506-verify.XXXXXX")
while read -r name _; do
    if test "$name" != name; then
        bash "$here/reconstruct.sh" "$name" "$work/tree"
        rm -rf -- "$work/tree"
    fi
done <"$here/sources.tsv"
rmdir "$work"
