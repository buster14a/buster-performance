#!/bin/bash
# build.sh TREE: builds pipe4 against a checkout of buster (main at 9d4cb47a9). The data comes from record.sh.
set -e
here=$(cd "$(dirname "$0")" && pwd)
cd "$1"
mapfile -d '' -t host < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
clang "${host[@]}" -O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Isrc -I"$here" -w -fno-stack-protector -fcf-protection=none -U_FORTIFY_SOURCE \
    -DBUSTER_WF_ENABLE_TRACE=0 -o "$here/pipe4" "$here/pipe4.c"
