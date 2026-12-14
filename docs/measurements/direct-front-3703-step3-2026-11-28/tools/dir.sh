#!/bin/bash
# dir.sh OUTDIR LISTFILE [options...]: the listed files by head and base.
T=/scratch/t
out=$1; list=$2; shift 2
rm -rf "$out"; mkdir -p "$out"
xargs -a "$list" -P 4 -I{} "$T/one.sh" "$out" {} "$@"
echo "files: $(wc -l < "$out/all.tsv")  same: $(grep -c '^same' "$out/all.tsv")  direct(head): $(cut -f2 "$out/all.tsv" | grep -c '^direct$')"
grep -v '^same' "$out/all.tsv" | head -40
