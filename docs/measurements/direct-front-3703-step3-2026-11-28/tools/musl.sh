#!/bin/bash
# musl.sh OUTDIR: the frozen musl units by head and base.
C=/scratch/corpus
T=/scratch/t
musl=$C/libc/musl
out=$1; rm -rf "$out"; mkdir -p "$out"
ls "$musl"/src/*/*.c "$musl"/src/*/x86_64/*.c | xargs -P 4 -I{} "$T/one.sh" "$out" {} -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$C/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" -I "$C/musl-generated/obj/include" -I "$musl/include"
echo "files: $(wc -l < "$out/all.tsv")  same: $(grep -c '^same' "$out/all.tsv")  direct(head): $(cut -f2 "$out/all.tsv" | grep -c '^direct$')"
grep -v '^same' "$out/all.tsv" | head -40
