#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use only the four images, in manifest order, after verifying their hashes.
set -euo pipefail
export LC_ALL=C
r=$(realpath "$(dirname "$0")/..")
sha256sum --quiet -c "$r/pins/images.sha256"
printf 'arm\tpad\tsection\tvaddr\toffset\tsize\tflags\n'
while read -r sha file; do
    IFS=/ read -r arm p name <<< "$file"
    readelf -WS "$file" | sed -nE 's/^[ ]*\[ *[0-9]+\] +/S /p' |
        awk -v a="$arm" -v p="${p#p}" 'BEGIN {OFS="\t"} $8~/A/{print a,p,$2,$4,$5,$6,$8}'
done < "$r/pins/images.sha256"
