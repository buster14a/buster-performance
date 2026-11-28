#!/bin/bash
# tdir.sh OUTDIR LISTFILE [tokdump options...]: the listed files' token streams by head and base.
T=/scratch/t
out=$1; list=$2; shift 2
mkdir -p "$out"
: > "$out/all.tsv"
xargs -a "$list" -P 4 -I{} "$T/tdone.sh" "$out" {} "$@"
echo "files: $(wc -l < "$out/all.tsv")  same: $(grep -c '^same	' "$out/all.tsv")  whole streams: $(cut -f2 "$out/all.tsv" | grep -c '^-$')  reasons differ: $(cut -f3 "$out/all.tsv" | grep -c .)"
grep -v '^same	' "$out/all.tsv" | cut -c1-300 | head -${SHOW:-30}
