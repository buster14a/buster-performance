#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ./settings.sh
mkdir -p src exe asm obj checks
if [[ ! -d src/base-s ]]; then tar -xf base-s.tar.xz -C src; fi
variants=(ppnop rmxp idivsame entry9 body9 tail18 align16 align32 align64 entryfall)
for v in "${variants[@]}"; do
    mkdir -p "src/$v"
    if [[ $v == rmxp || $v == idivsame ]]; then f=lvm; else f=ldo; fi
    cp "src/base-s/$f.s" "src/$v/$f.s"
    if [[ $v == ppnop || $v == rmxp ]]; then
        patch --quiet "src/$v/$f.s" "$v.diff"
    else
        patch --quiet "src/$v/$f.s" "$v.patch"
    fi
done
snapshot_load
while read -r order files; do
    dir="obj/$order"
    mkdir -p "$dir"
    python3 pad.py src/base-s "asm/$order/base" "$order"
    for f in $files; do
        as "asm/$order/base/$f.s" -o "$dir/$f.o"
    done
    for v in base "${variants[@]}"; do
        if [[ $v == rmxp || $v == idivsame ]]; then f=lvm; else f=ldo; fi
        if [[ $v != base ]]; then
            python3 pad.py "src/$v" "asm/$order/$v" "$order"
            as "asm/$order/$v/$f.s" -o "$dir/$f-$v.o"
        fi
        objects=()
        for object in $files; do
            if [[ $object == "$f" && $v != base ]]; then object+=-$v; fi
            objects+=("$dir/$object.o")
        done
        cc -o "exe/lua-$v-o$order" "${objects[@]}" -lm -ldl
    done
    printf '%s\n' "$order"
done < orders.txt
snapshot_load
sha256sum exe/* > executables.sha256
