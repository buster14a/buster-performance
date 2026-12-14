#!/usr/bin/env bash
set -euo pipefail
src=$(cd "$(dirname "$0")" && pwd)
: "${BASE:?}" "${HEAD_COMPILER:?}" "${CLANG:?}" "${XXHASH_SRC:?}" "${UCD_PROPERTIES:?}" "${BUSTER_FROZEN_CORPUS:?}" "${OUTPUT_DIR:?}"
mkdir -p "$OUTPUT_DIR"; cd "$OUTPUT_DIR"; export INPUTS="$PWD"
cp "$src/bitmap.c" .
python3 "$src/ucd.py" "$UCD_PROPERTIES" ucd.bin
python3 "$src/offsets.py" offsets.c
"$CLANG" -O2 -march=x86-64-v4 -c "$src/offsets-driver.c" -o offsets-driver.o
"$CLANG" -O2 -c "$src/bitmap-driver.c" -o bitmap-driver.o
"$CLANG" -O2 -c "$src/hash-driver.c" -o hash-driver.o
"$CLANG" -O2 -DXXH_VECTOR=0 -c "$XXHASH_SRC/xxhash.c" -o reference.o
"$CLANG" -no-pie hash-driver.o reference.o -o reference
file="$BUSTER_FROZEN_CORPUS/sqlite/sqlite3.c"
for n in short long; do ./reference "$n" "$file" "$n.gold" make > "$n-expected.output"; done
sed '/^#define XXH_IMPLEMENTATION /d' "$XXHASH_SRC/tests/sanity_test.c" > sanity-driver.c
"$CLANG" -O2 -include stdlib.h -include string.h -I"$XXHASH_SRC/tests" -c sanity-driver.c -o sanity-driver.o
for side in base head; do
    compiler=$BASE; [[ $side != head ]] || compiler=$HEAD_COMPILER
    for n in library library-avx2 library-avx512 bitmap16 bitmap32 bitmap64 offsets sqlite; do
        bash "$src/workload.sh" "$compiler" "$n" "$PWD/$n-$side.o"
        case "$n" in
          library*) "$CLANG" -no-pie sanity-driver.o "$n-$side.o" -o "$n-sanity-$side"
            "./$n-sanity-$side" > "$n-sanity-$side.output" 2>&1
            grep -Fq 'passes 49948 tests' "$n-sanity-$side.output";;
          bitmap*) "$CLANG" -no-pie bitmap-driver.o "$n-$side.o" -o "$n-$side"; "./$n-$side" ucd.bin > "$n-$side.output";;
          offsets) "$CLANG" -no-pie offsets-driver.o "$n-$side.o" -o "$n-$side"; "./$n-$side" > "$n-$side.output";;
        esac
    done
    "$CLANG" -no-pie hash-driver.o "library-$side.o" -o "hash-$side"
    for n in short long; do "./hash-$side" "$n" "$file" "$n.gold" check > "$n-$side.output"; cmp "$n-$side.output" "$n-expected.output"; done
done
for n in library-avx2 library-avx512 sqlite; do cmp "$n-base.o" "$n-head.o"; done
for n in offsets bitmap16 bitmap32 bitmap64 short long; do cmp "$n-base.output" "$n-head.output"; cat "$n-head.output"; done
python3 "$src/objects.py" "$PWD" > observed.tsv
if test -f "$src/objects.tsv"; then cmp "$src/objects.tsv" observed.tsv; fi
