#!/usr/bin/env bash
# usage: pairdiff.sh CC LISTFILE OUTDIR -- compiles LISTFILE's units as one batch with the pool on and off, and prints
# the units whose objects differ
set -uo pipefail
cc="$1"; list="$2"; out="$3"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
M=$C/libc/musl
MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
rm -rf "$out/on" "$out/off"; mkdir -p "$out/on" "$out/off"
(cd "$out/on" && "$cc" -c $MF --preamble-stats $(cat "$list") 2> stats.txt)
(cd "$out/off" && "$cc" -c $MF --no-preamble-pool $(cat "$list"))
for f in $(cat "$list"); do b=$(basename "$f" .c).o; cmp -s "$out/on/$b" "$out/off/$b" || echo "DIFF $f"; done
cat "$out/on/stats.txt" | head -3
