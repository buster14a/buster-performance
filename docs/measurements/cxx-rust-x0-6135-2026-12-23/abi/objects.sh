#!/bin/bash
# What clang's -O0 objects of the units hold, with and without -ffunction-sections and -fdata-sections (LLVM builds with both).
# usage: X0=CORPUS objects.sh WORK
here=$(cd "$(dirname "$0")" && pwd)
export here WORK=$1
. "$here/../corpus/flags.sh"
one()
{
    . "$here/../corpus/flags.sh"
    local u=$1 own=$2 o=$WORK/$1.$2.o
    clang++ $(x0_flags "$u") -w -O0 $([ "$own" = own ] && echo -ffunction-sections -fdata-sections) -c $(x0_src "$u") -o "$o"
    python3 "$here/objects.py" "$u" "$own" "$o"
    rm -f "$o"
}
export -f one
printf 'unit\tsections_of_their_own\tbytes\tsections\tgroups\tsymbols\trelocations\ttext\texception_tables\ttheir_bytes\teh_frame\n'
for u in $(x0_units); do echo "$u shared"; echo "$u own"; done | xargs -P "$(nproc)" -L 1 bash -c 'one $0 $1' | sort -k1,1 -k2,2r
