#!/bin/bash
# lib.sh TREE: builds engine.so (see engine.c) from a copy of TREE's source with one line more: the places of each body's strings are kept.
set -e
here=$(cd "$(dirname "$0")" && pwd); cd "$1"
mapfile -d '' -t host < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT; cp -r src "$t/src"
sed -i 's|^\( *\)wf_lower_function_body_fast(eng, tile, body_start + 1u, body_end);|\1LVX_BODY(eng, fn_id, body_start + 1u, body_end);\n&|' "$t/src/buster/compiler/lower.c"
[ "$(grep -c LVX_BODY "$t/src/buster/compiler/lower.c")" = 1 ]
clang "${host[@]}" -O2 -fPIC -shared -fvisibility=hidden -fno-strict-aliasing -fsigned-char -ffp-contract=off -I"$t/src" -I"$here" -w -fno-stack-protector -fcf-protection=none -U_FORTIFY_SOURCE -DBUSTER_WF_ENABLE_TRACE=0 -Wl,-Bsymbolic -o "$here/engine.so" "$here/engine.c"
