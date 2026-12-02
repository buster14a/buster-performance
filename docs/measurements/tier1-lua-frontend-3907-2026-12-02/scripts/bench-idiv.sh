#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ./settings.sh
variants=("$@")
if [[ $# == 0 ]]; then variants=(idivfront idivmid idivrejoin idivsplit); fi
for v in "${variants[@]}"; do
    mkdir -p "src/$v"
    cp src/base-s/lvm.s "src/$v/lvm.s"
    patch --quiet "src/$v/lvm.s" "$v.patch"
done
snapshot_load
while read -r order files; do
    dir=obj/$order
    for v in "${variants[@]}"; do
        python3 pad.py "src/$v" "asm/$order/$v" "$order"
        as "asm/$order/$v/lvm.s" -o "$dir/lvm-$v.o"
        objects=()
        for object in $files; do
            if [[ $object == lvm ]]; then object+=-$v; fi
            objects+=("$dir/$object.o")
        done
        cc -o "exe/lua-$v-o$order" "${objects[@]}" -lm -ldl
    done
done < orders.txt
snapshot_load
for v in "${variants[@]}"; do sha256sum exe/lua-"$v"-o*; done > "${variants[0]}-executables.sha256"
