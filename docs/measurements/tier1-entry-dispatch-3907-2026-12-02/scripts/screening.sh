#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ../settings.sh
variants=("$@")
if [[ $# == 0 ]]; then variants=(short1 short2 short3 short4 long3 move1 move2 move3 move4 move5 lea fillfall); fi
mkdir -p experiments exe runs
for v in "${variants[@]}"; do
  mkdir -p "experiments/$v/src"
  cp ../current-obj/main/lua/*.s "experiments/$v/src/"
  patch --quiet -d "experiments/$v/src" -p1 < "assembly/$v.diff"
  for file in "experiments/$v/src"/*.s; do
    if cmp -s "$file" "../current-obj/main/lua/${file##*/}"; then rm "$file"; fi
  done
done
snapshot_load
while read -r order files; do
  for v in "${variants[@]}"; do
    dir="$PWD/experiments/$v/o$order"
    python3 ../pad.py "experiments/$v/src" "$dir" "$order"
    for asm in "$dir"/*.s; do
      [[ -f $asm ]] || continue
      as -o "${asm%.s}.o" "$asm"
    done
    objs=()
    for unit in $files; do
      if [[ -f $dir/$unit.o ]]; then objs+=("$dir/$unit.o"); else objs+=("../current-obj/main/o$order/$unit.o"); fi
    done
    cc -o "exe/lua-$v-o$order" "${objs[@]}" -lm -ldl
  done
done < ../orders.txt
snapshot_load
