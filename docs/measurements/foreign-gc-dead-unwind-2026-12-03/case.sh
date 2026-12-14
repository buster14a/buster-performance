#!/usr/bin/env bash
set -euo pipefail
# Run from the directory containing the fixed input objects or provide its absolute path as the fifth argument.
compiler=$1; name=$2; mode=$3; output=$4; inputs=${5:-$PWD}
cd "$inputs"
opts=(--lanes 1); test "$mode" != scalar || opts+=(--scalar)
opts+=(--gc-sections -static -e _start)
case "$name" in
    all-dead) objs=(entry.o functions.o);;
    last-live) opts+=(-u scaler_4095); objs=(entry.o functions.o);;
    all-live) opts+=(-u scaler_0); objs=(entry.o unsectioned.o);;
    no-gc) opts=(--lanes 1 --no-gc-sections -static -e _start); test "$mode" != scalar || opts+=(--scalar); objs=(entry.o functions.o);;
    lib-adler) objs=(adler-entry.o zlib/*.o);;
    zlib-dead) objs=(entry.o zlib/*.o);;
    zstd-work) opts=(--lanes 1 --gc-sections -no-pie --dynamic-linker /lib64/ld-linux-x86-64.so.2 -e _start); test "$mode" != scalar || opts+=(--scalar); objs=(zstd-entry.o zstd-work.o zstd/*.o "${UNWIND_LIBC:-/lib/x86_64-linux-gnu/libc.so.6}");;
    zstd-dead) objs=(entry.o zstd/*.o);;
esac
if test -n "${UNWIND_EXEC:-}"; then exec "$UNWIND_EXEC" "$compiler" link-foreign "${opts[@]}" -o "$output" "${objs[@]}"; fi
exec "$compiler" link-foreign "${opts[@]}" -o "$output" "${objs[@]}"
