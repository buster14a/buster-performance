#!/bin/bash
# build.sh TREE: builds pipe4 and decl against a checkout of buster (main at 9d4cb47a9). The data comes from record.sh. EXTRA=-DDECLS lets the stream pass hand over what decl needs.
set -e
here=$(cd "$(dirname "$0")" && pwd)
cd "$1"
mapfile -d '' -t host < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
for program in ${PROGRAMS:-pipe4 decl}; do
clang "${host[@]}" -O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Isrc -I"$here" -w -fno-stack-protector -fcf-protection=none -U_FORTIFY_SOURCE \
    -DBUSTER_WF_ENABLE_TRACE=0 $EXTRA -o "$here/$program" "$here/$program.c"
done
