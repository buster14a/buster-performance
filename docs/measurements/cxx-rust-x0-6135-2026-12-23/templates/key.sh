#!/bin/bash
# clang's answers for each unit. usage: X0=corpus key.sh PLUGIN OUT [UNIT...]
# OUT/UNIT.key is the unit's, OUT/UNIT.headers.key that of its #include lines alone (what a header image would hold).
here=$(cd "$(dirname "$0")" && pwd)
export X0 here PLUGIN=$1 OUT=$2
shift 2
. "$here/../corpus/flags.sh"
one()
{
    . "$here/../corpus/flags.sh"
    local src
    src=$(x0_src "$1")
    if [ "$2" = headers ]; then
        mkdir -p "$OUT/headers"
        # Beside the source, so that its quoted includes are found, by -iquote.
        grep '^ *# *include' "$src" > "$OUT/headers/$1.cpp"
        X0_KEY=$OUT/$1.headers.key clang++ $(x0_flags "$1") -iquote "$(dirname "$src")" -w -fplugin="$PLUGIN" -fsyntax-only "$OUT/headers/$1.cpp"
    else
        X0_KEY=$OUT/$1.key clang++ $(x0_flags "$1") -w -fplugin="$PLUGIN" -fsyntax-only "$src"
    fi
    echo "$1 $2 $?"
}
export -f one
for u in $([ $# -gt 0 ] && printf '%s\n' "$@" || x0_units); do echo "$u unit"; echo "$u headers"; done | xargs -P "$(nproc)" -L 1 bash -c 'one $0 $1'
