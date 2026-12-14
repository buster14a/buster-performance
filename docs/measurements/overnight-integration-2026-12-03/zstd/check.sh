#!/usr/bin/env bash
set -euo pipefail
p=$PWD; tc=${CLANG:?}; z=${ZSTD_SRC:?}; c=${BUSTER_FROZEN_CORPUS:?}
"$tc" -O2 -I"$z/lib" -c codec.c -o codec.o
"$tc" -O2 -I"$z/lib" -c "$z/build/single_file_libs/examples/roundtrip.c" -o roundtrip.o
for side in clang base head; do
  "$tc" -no-pie codec.o "$side"/*.o -lm -pthread -o "codec-$side"
  "$tc" -no-pie roundtrip.o "$side"/*.o -lm -pthread -o "roundtrip-$side"
  "./roundtrip-$side" > "roundtrip-$side.out"
  if [[ $side == clang ]]; then "./codec-clang" make "$c/sqlite/sqlite3.c" archive.zst; fi
  for mode in compress decompress; do "./codec-$side" "$mode" "$c/sqlite/sqlite3.c" archive.zst > "$mode-$side.out"; done
done
cmp roundtrip-clang.out roundtrip-base.out
cmp roundtrip-clang.out roundtrip-head.out
for mode in compress decompress; do cmp "$mode-clang.out" "$mode-base.out"; cmp "$mode-clang.out" "$mode-head.out"; cat "$mode-head.out"; done
