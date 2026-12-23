#!/bin/bash
# clang's expanded tokens of each unit, for compare.py. usage: X0=corpus clang-tokens.sh OUT [UNIT...]   (minutes: clang writes them unbuffered)
here=$(cd "$(dirname "$0")" && pwd)
export X0 here OUT=$1
shift
. "$here/../corpus/flags.sh"
one() { . "$here/../corpus/flags.sh"; clang++ $(x0_flags "$1") -w -fsyntax-only -Xclang -dump-tokens "$(x0_src "$1")" 2>&1 | gzip -1 > "$OUT/$1.clang.gz"; echo "$1"; }
export -f one
{ [ $# -gt 0 ] && printf '%s\n' "$@" || x0_units; } | xargs -P "$(nproc)" -I{} bash -c 'one {}'
