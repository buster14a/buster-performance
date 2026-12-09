#!/bin/bash
# rows.sh TREE LOGDIR: CI's tape rows (correctness.tests' differential, assembly and stream rows) with TREE's
# build/compiler, each row's output in LOGDIR/NAME.txt and a line per row in LOGDIR/summary.txt.
tree=$1
logs=$2
mkdir -p "$logs"
cd "$tree" || exit 1
export BUSTER_CORPUS=/home/user/buster/build/corpus
BUSTER_COMPILER=${COMPILER:-$tree/build/compiler}
corpus=(--predefines "$BUSTER_CORPUS/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
    -isystem "$BUSTER_CORPUS/headers/usr/lib/clang/23/include" -isystem "$BUSTER_CORPUS/headers/usr/local/include" -isystem "$BUSTER_CORPUS/headers/usr/include")
musl="$BUSTER_CORPUS/libc/musl"
muslopts=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$BUSTER_CORPUS/musl-generated/obj/src/internal"
    -I "$musl/src/include" -I "$musl/src/internal" -I "$BUSTER_CORPUS/musl-generated/obj/include" -I "$musl/include")
: > "$logs/summary.txt"
row()
{
    local name=$1
    shift
    "$@" > "$logs/$name.txt" 2>&1
    local status=$?
    echo "$name exit $status: $(grep -E '^test-tape: (with --tape-pipe|[0-9]+ |the tape path|.*floor)' "$logs/$name.txt" | tail -2 | tr '\n' ' ')" >> "$logs/summary.txt"
}
row diff-tests "$BUSTER_COMPILER" test-tape --differential --jobs 4 --tape-ceiling 0 --tape-floor 752 tests -- "${corpus[@]}"
row diff-ctest "$BUSTER_COMPILER" test-tape --differential --jobs 4 --tape-ceiling 0 --tape-floor 197 build/c-testsuite/tests/single-exec -- "${corpus[@]}"
row diff-musl "$BUSTER_COMPILER" test-tape --differential --jobs 4 --tape-ceiling 0 --tape-floor 335 "$musl/src/math" -- "${muslopts[@]}"
row asm-tests "$BUSTER_COMPILER" test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 750 --leave-ceiling 3 tests -- "${corpus[@]}"
row asm-ctest "$BUSTER_COMPILER" test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 197 build/c-testsuite/tests/single-exec -- "${corpus[@]}"
row asm-ctest-g "$BUSTER_COMPILER" test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 197 build/c-testsuite/tests/single-exec -- -g --tape "${corpus[@]}"
row asm-musl "$BUSTER_COMPILER" test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 1372 "$musl/src" -- "${muslopts[@]}"
row asm-sqlite "$BUSTER_COMPILER" test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 1 "$BUSTER_CORPUS/sqlite" -- "${corpus[@]}" -DSQLITE_OMIT_LOAD_EXTENSION \
  -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I "$BUSTER_CORPUS/sqlite"
row cross "$BUSTER_COMPILER" test-tape --cross-check
row stream "$BUSTER_COMPILER" test-tape-stream -w --expect-taken 951 tests/tape-stream/*.c
row stream-ctest "$BUSTER_COMPILER" test-tape-stream -w --expect-taken 125 "${corpus[@]}" $(sed -n 's|^\([0-9][0-9]*\)$|build/c-testsuite/tests/single-exec/\1.c|p' tests/c-testsuite/subset.txt)
row ao-cross "$BUSTER_COMPILER" test-assembly-output --cross-check
row ao-ctest "$BUSTER_COMPILER" test-assembly-output --c-testsuite build/c-testsuite --subset tests/c-testsuite/subset.txt
echo done >> "$logs/summary.txt"
