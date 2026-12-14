#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ./settings.sh
variants=(entrydead9 entrywide9 entrywhole9)
for v in "${variants[@]}"; do
    mkdir -p "src/$v"
    cp src/base-s/ldo.s "src/$v/ldo.s"
    patch --quiet "src/$v/ldo.s" "$v.patch"
done
snapshot_load
while read -r order files; do
    dir=obj/$order
    for v in "${variants[@]}"; do
        python3 pad.py "src/$v" "asm/$order/$v" "$order"
        as "asm/$order/$v/ldo.s" -o "$dir/ldo-$v.o"
        objects=()
        for object in $files; do
            if [[ $object == ldo ]]; then object+=-$v; fi
            objects+=("$dir/$object.o")
        done
        cc -o "exe/lua-$v-o$order" "${objects[@]}" -lm -ldl
    done
done < orders.txt
snapshot_load
sha256sum exe/lua-entry{dead,wide,whole}9-o* > precalls-executables.sha256
