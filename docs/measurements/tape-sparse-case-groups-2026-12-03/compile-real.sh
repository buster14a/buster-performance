#!/usr/bin/env bash
set -euo pipefail
bin=$1; name=$2; out=$3
root=$(cd "$(dirname "$0")" && pwd)
corpus=${BUSTER_FROZEN_CORPUS:?set BUSTER_FROZEN_CORPUS}
lua=${BUSTER_LUA_SOURCE:?set BUSTER_LUA_SOURCE}
flags=(--lanes 1 --predefines "$corpus/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include" --tape -c)
case $name in
    sqlite) src="$corpus/sqlite/sqlite3.c"; flags+=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$corpus/sqlite");;
    lua) src="$lua/llex.c"; flags+=(-I"$lua");;
    groups) src="$root/groups.c";;
    classify|early) src="$root/classify.c"; flags+=(-DCONTROL=0);;
    generated) src=${GENERATED_SOURCE:?set GENERATED_SOURCE};;
    control) src="$root/classify.c"; flags+=(-DCONTROL=1);;
    *) exit 2;;
esac
"$bin" "${flags[@]}" "$src" -o "$out"
readelf -p .comment "$out" | grep -q 'buster tape'
