#!/bin/bash
# Each unit's fact graph and the symbols of clang's object. usage: X0=corpus facts.sh PLUGIN OUT [UNIT...]
here=$(cd "$(dirname "$0")" && pwd)
export X0 here PLUGIN=$1 OUT=$2
shift 2
. "$here/../corpus/flags.sh"
mkdir -p "$OUT"
one()
{
    . "$here/../corpus/flags.sh"
    local src
    src=$(x0_src "$1")
    X0_FACTS=$OUT/$1.facts clang++ $(x0_flags "$1") -w -fplugin="$PLUGIN" -fsyntax-only "$src"
    local status=$?
    clang++ $(x0_flags "$1") -w -O0 -c "$src" -o "$OUT/$1.o" && llvm-nm-23 -a "$OUT/$1.o" > "$OUT/$1.nm"
    rm -f "$OUT/$1.o"
    echo "$1 $status $?"
}
export -f one
for u in $([ $# -gt 0 ] && printf '%s\n' "$@" || x0_units); do echo "$u"; done | xargs -P "$(nproc)" -I{} bash -c 'one {}'
