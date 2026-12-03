#!/usr/bin/env bash
set -euo pipefail
bin=$1; name=$2; output=$(realpath -m "$3"); shift 3
corpus=${BUSTER_FROZEN_CORPUS:?set BUSTER_FROZEN_CORPUS}
lua=${LUA_SRC:?set LUA_SRC}
inputs=${INPUTS:?set INPUTS}
flags=(--lanes 1 --predefines "$corpus/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include" --tape -c)
case "$name" in
    sqlite*) cd "$corpus/sqlite"; file=sqlite3.c; flags+=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$corpus/sqlite")
        case "$name" in sqlite-debug) flags+=(-DSQLITE_DEBUG=1);; sqlite-memdebug) flags+=(-DSQLITE_MEMDEBUG=1);; esac;;
    lua-*) cd "$lua"; file="${name#lua-}.c"; flags+=(-DLUA_USE_APICHECK -I"$lua");;
    repeated|unique|colliding) cd "$inputs"; file="$name.c";;
    *) exit 2;;
esac
"$bin" "${flags[@]}" "$@" "$file" -o "$output"
