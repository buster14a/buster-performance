#!/usr/bin/env bash
# verify-musl.sh CORPUS UNIT-LIST BASE HEAD OUTPUT
# UNIT-LIST is attested-census-2531-2026-11-12/results/musl-units.txt in this repository.
set -euo pipefail
export LC_ALL=C
corpus=$(realpath "$1")
list=$(realpath "$2")
base=$(realpath "$3")
head=$(realpath "$4")
mkdir -p "$5"
out=$(realpath "$5")
musl=$corpus/libc/musl
gen=$corpus/musl-generated/obj
opts=(--lanes 1 -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$gen/src/internal" -I "$musl/src/include" -I "$musl/src/internal" -I "$gen/include" -I "$musl/include")
units=()
while IFS= read -r unit; do units+=("$musl/${unit#*/libc/musl/}"); done < "$list"
for arm in base head; do
    mkdir -p "$out/$arm"
    cd "$out/$arm"
    compiler=$base mode=off
    if [[ $arm == head ]]; then compiler=$head mode=on; fi
    "$compiler" "${opts[@]}" "--attested=$mode" -c "${units[@]}" > stdout.txt 2> stderr.txt
    sha256sum -- *.o > objects.txt
    [[ $(wc -l < objects.txt) -eq ${#units[@]} ]]
done
for name in stdout.txt stderr.txt objects.txt; do cmp "$out/base/$name" "$out/head/$name"; done
wc -lc "$out/head/"{objects.txt,stderr.txt}
sha256sum "$out/head/"{objects.txt,stderr.txt,stdout.txt}
