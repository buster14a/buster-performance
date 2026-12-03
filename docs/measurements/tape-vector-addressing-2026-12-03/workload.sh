#!/usr/bin/env bash
set -euo pipefail
compiler=$1; name=$2; dest=$(realpath -m "$3")
corpus=${BUSTER_FROZEN_CORPUS:?}; inputs=${INPUTS:?}
flags=(--lanes 1 --predefines "$corpus/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include" --tape -c)
case "$name" in
  library*) cd "${XXHASH_SRC:?}"; file=xxhash.c; case "$name" in library) n=1;; library-avx2) n=2;;library-avx512) n=3;;esac; flags+=(-DXXH_VECTOR="$n");;
  bitmap*) cd "$inputs"; file=bitmap.c; flags+=(-DWIDTH="${name#bitmap}");;
  sqlite) cd "$corpus/sqlite"; file=sqlite3.c; flags+=(-I"$corpus/sqlite" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE);;
  offsets) cd "$inputs"; file=offsets.c;;
  *) exit 2;;
esac
"$compiler" "${flags[@]}" "$file" -o "$dest"
