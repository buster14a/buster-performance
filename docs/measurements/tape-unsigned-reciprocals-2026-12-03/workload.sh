#!/usr/bin/env bash
set -euo pipefail
bin=$1; name=$2; out=$(realpath -m "$3")
corpus=${BUSTER_FROZEN_CORPUS:?}; inputs=${INPUTS:?}
flags=(--lanes 1 --predefines "$corpus/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include" --tape -c)
case "$name" in
  sqlite) cd "$corpus/sqlite"; file=sqlite3.c; flags+=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$corpus/sqlite");;
  decimal) cd "${GNULIB_DIR:?}"; file=umaxtostr.c; flags+=(-I"$inputs" -I"$GNULIB_DIR");;
  git) cd "$inputs"; file=git-kernel.c;;
  control|generated) cd "$inputs"; file="$name.c";;
  *) exit 2;;
esac
"$bin" "${flags[@]}" "$file" -o "$out"
