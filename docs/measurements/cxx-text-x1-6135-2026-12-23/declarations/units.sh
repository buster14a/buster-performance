#!/bin/bash
# Compares the index of X0's 17 units with clang's declarations. usage: units.sh DRIVER PLUGIN [UNIT...]
# X0 is the directory that X0's corpus was unpacked in, and FLAGS X0's corpus/flags.sh.
set -uo pipefail
export d=$(realpath "$1") plugin=$(realpath "$2") out=${OUT:-out-units}
shift 2
. "$FLAGS"
mkdir -p "$out"
one()
{
    CXX_DECLS=$out/$1.raw clang++ $(x0_flags "$1") -w -fplugin="$plugin" -fsyntax-only "$(x0_src "$1")"
    LC_ALL=C sort -k1n -k2 "$out/$1.raw" > "$out/$1.clang"
    "$d" $(x0_flags "$1") --declarations "$(x0_src "$1")" | LC_ALL=C sort -k1n -k2 > "$out/$1.ours"
    diff "$out/$1.clang" "$out/$1.ours" > "$out/$1.diff"
    echo "$1: $(wc -l < "$out/$1.clang") declarations, missing $(grep -c '^<' "$out/$1.diff"), extra $(grep -c '^>' "$out/$1.diff")"
}
export -f one x0_row x0_src x0_flags
export X0
printf '%s\n' ${*:-$(x0_units)} | xargs -P4 -I{} bash -c 'one {}'
