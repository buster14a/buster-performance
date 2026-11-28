#!/bin/bash
# musl-dumps.sh BINARY OUT: the recording of every musl unit the direct path compiles (status 0), one directory a unit
# under OUT, with the options of the 9700X job's musl corpus. BINARY is a harness built with -DBUSTER_DIRECT_DUMP.
# Prints the units' count and the taken ones'; OUT/units.txt lists the directories of the direct units.
W=$(cd "$(dirname "$0")" && pwd)
C=${C:-/home/user/work/corpus}
M=$C/libc/musl
b=$1; out=$2
mkdir -p "$out"
: > "$out/units.txt"; : > "$out/refused.txt"
all=0; direct=0
for f in "$M"/src/*/*.c "$M"/src/*/x86_64/*.c; do
    all=$((all + 1))
    rel=${f#"$M"/src/}
    name=${rel%.c}; name=${name//\//__}
    d=$out/$name
    mkdir -p "$d"
    if BUSTER_DIRECT_DUMP_DIR=$d FEATURES=${FEATURES:-$W/features.txt} "$b" --predefines "$C/provenance/gnu17-pinned-predefines.txt" \
        -isystem "$C/headers/usr/lib/clang/23/include" -D_XOPEN_SOURCE=700 "-I$M/arch/x86_64" "-I$M/arch/generic" "-I$C/musl-generated/obj/src/internal" \
        "-I$M/src/include" "-I$M/src/internal" "-I$C/musl-generated/obj/include" "-I$M/include" "$f" --repeat 1 -o "$d/unit.o" > "$d/log.txt" 2>&1 \
        && grep -q "^ok 1" "$d/gen.txt" 2>/dev/null; then
        direct=$((direct + 1))
        rm -f "$d/unit.o"
        echo "$d" >> "$out/units.txt"
    else
        echo "$rel: $(tail -1 "$d/log.txt" 2>/dev/null)" >> "$out/refused.txt"
        rm -rf "$d"
    fi
done
echo "musl units $all, compiled by the direct path and recorded $direct"
