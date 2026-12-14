#!/usr/bin/env bash
# usage: mrun.sh CC OUTDIR UNIT...  -- batch with the pool on and off; prints units whose objects differ
cc="$1"; out="$2"; shift 2
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
rm -rf "$out"; mkdir -p "$out/on" "$out/off"
(cd "$out/on" && "$cc" -c $MF --preamble-trace "$@" 2> trace.txt)
(cd "$out/off" && "$cc" -c $MF --no-preamble-pool "$@")
for f in "$@"; do b=$(basename "$f" .c).o; cmp -s "$out/on/$b" "$out/off/$b" && echo "same $f" || echo "DIFF $f"; done
sed 's|.*/mrepro/||' "$out/on/trace.txt"
