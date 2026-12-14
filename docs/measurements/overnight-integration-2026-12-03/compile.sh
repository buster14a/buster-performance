#!/usr/bin/env bash
set -euo pipefail
compiler=$1; name=$2; out=$(realpath -m "$3")
c=${BUSTER_FROZEN_CORPUS:?}; lua=${LUA_SRC:?}
flags=(--lanes 1 --predefines "$c/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$c/headers/usr/lib/clang/23/include" -isystem "$c/headers/usr/local/include" -isystem "$c/headers/usr/include" --tape -c)
case "$name" in
  lua) cd "$lua"; flags+=(-DLUA_USE_APICHECK -I"$lua"); mkdir -p "$out"
    for f in *.c; do [[ $f != luac.c ]] || continue; "$compiler" "${flags[@]}" "$f" -o "$out/${f%.c}.o"; done;;
  sqlite|sqlite-debug) cd "$c/sqlite"; flags+=(-I"$c/sqlite" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE)
    [[ $name != sqlite-debug ]] || flags+=(-g)
    "$compiler" "${flags[@]}" sqlite3.c -o "$out";;
  xxhash) cd "${XXHASH_SRC:?}"; "$compiler" "${flags[@]}" -DXXH_VECTOR=1 xxhash.c -o "$out";;
  *) exit 2;;
esac
