#!/usr/bin/env bash
set -euo pipefail
compiler=$1; name=$2; dest=$(realpath -m "$3")
cd "${DEBUG_INPUTS:?set DEBUG_INPUTS}"
flags=(--lanes 1 --predefines corpus/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem corpus/headers/usr/lib/clang/23/include -isystem corpus/headers/usr/local/include -isystem corpus/headers/usr/include --tape -c)
if [[ $name == plain-* ]]; then name=${name#plain-}; else flags+=(-g); fi
case "$name" in
    shadow) flags+=(-Ishadow-headers);;
    sqlite-marked|sqlite-unmarked|lemon) flags+=(-Icorpus/sqlite -Itsrc -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE);;
esac
"$compiler" "${flags[@]}" "$name.c" -o "$dest"
