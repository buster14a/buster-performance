#!/bin/bash
# Writes each unit's C++ tape. usage: X0=corpus GEN=generated tapes.sh X0_CXX OUT [UNIT...]
here=$(cd "$(dirname "$0")" && pwd)
export X0 GEN here BIN=$1 OUT=$2
shift 2
. "$here/../corpus/flags.sh"
one() { . "$here/../corpus/flags.sh"; . "$here/../text/x0-run.sh"; X0_TAPE=$OUT/$1.tape x0_text "$BIN" "$1" > /dev/null || echo "$1 failed"; }
export -f one
mkdir -p "$OUT"
for u in $([ $# -gt 0 ] && printf '%s\n' "$@" || x0_units); do echo "$u"; done | xargs -P "$(nproc)" -I{} bash -c 'one {}'
