#!/bin/bash
set -eu -o pipefail
cd "$(dirname "$0")"
root=$PWD
mkdir -p source receipts
tar xzf source.tar.gz -C source
cd source
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-2755 EXCLUSIVE_TITLE="Measure compile time and text growth of the fixed unroller on SQLite and compiler main" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3714
export SOURCE_DATE_EPOCH=1792454400
"$lock" timeout 600 env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release > "$root/build.log" 2>&1
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
printf '%s  %s\n' 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sq/sqlite3.c" | sha256sum -c
for work in sqlite main; do
    args=(--tier1 --lanes 1 -c -O2 -march=znver5)
    if [[ $work == sqlite ]]; then
      args+=(-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_ENABLE_RTREE "-I$sq" "$sq/sqlite3.c")
    else
      args+=(-Isrc -fwrapv -funsigned-char -fno-strict-aliasing --predefines "$root/predefines.h" src/buster/compiler/main.c)
    fi
    "$lock" timeout 240 taskset -c 2 ./build/compiler measure-compile --runs 7 --variant --tier1-passes=+vectorize,+unroll -- "${args[@]}" > "$root/receipts/$work.timing" 2>&1
    for mode in default unrolled; do
      extra=()
      if [[ $mode == unrolled ]]; then extra+=(--tier1-passes=+vectorize,+unroll); fi
      "$lock" timeout 120 taskset -c 2 ./build/compiler "${extra[@]}" --tier1-report "${args[@]}" -o "$root/receipts/$work-$mode.o" > "$root/receipts/$work-$mode.log" 2>&1
      size "$root/receipts/$work-$mode.o" > "$root/receipts/$work-$mode.size"
    done
done
