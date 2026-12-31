#!/bin/bash
# Add the pool-threshold generator to the same differential harness as the other grids.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
d=$(mktemp -d "${TMPDIR:-/tmp}/6506-boundary.XXXXXX")
cp "$here/generate-boundary.c" "$here/../../checks/main.c" "$d/"
sed 's/|queue)/|queue|boundary)/' "$here/../../checks/differential.sh" >"$d/differential.sh"
for level in cc opt; do
    mode=-O0
    prefix=tfront
    if test "$level" = opt; then mode=-O2; prefix=tfront-opt; fi
    bash "$d/differential.sh" "$1/buster-$level" "$2/buster-$level" "$mode" boundary 0 255 71 >"$d/$prefix-bound.tsv"
    diff -u "$here/$prefix-bound.tsv" "$d/$prefix-bound.tsv"
done
rm -rf -- "$d"
