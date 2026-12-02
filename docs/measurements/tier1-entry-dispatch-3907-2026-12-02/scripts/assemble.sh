#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ../settings.sh
variant=$1
compiler=$(realpath "$2")
work=$PWD/current-obj/$variant
mkdir -p "$work/lua" "$work/st"
read -r _ units < ../orders.txt
snapshot_load
for unit in $units; do
    "$compiler" --tier1 --lanes 1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX '-Dluai_makeseed(L)=0x2768u' \
        -S -o "$work/lua/$unit.s" "$INPUTS/lua/lua-5.4.8/src/$unit.c"
done
"$compiler" --tier1 --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE \
    -I"$INPUTS/sqlite" -I"$INPUTS/st" -S -o "$work/st/speedtest1.s" "$INPUTS/st/speedtest1-unity.c"
while read -r order files; do
    dir="$work/o$order"
    python3 ../pad.py "$work/lua" "$dir" "$order"
    objects=()
    for unit in $files; do
        as -o "$dir/$unit.o" "$dir/$unit.s"
        objects+=("$dir/$unit.o")
    done
    cc -o "exe/lua-$variant-o$order" "${objects[@]}" -lm -ldl
    if (( order < 32 )); then
        python3 ../pad.py "$work/st" "$dir/st" "$order"
        as -o "$dir/st/speedtest1.o" "$dir/st/speedtest1.s"
        cc -o "exe/st-$variant-o$order" "$dir/st/speedtest1.o" -lm
    fi
done < ../orders.txt
sha256sum exe/lua-"$variant"-o* exe/st-"$variant"-o*
snapshot_load
