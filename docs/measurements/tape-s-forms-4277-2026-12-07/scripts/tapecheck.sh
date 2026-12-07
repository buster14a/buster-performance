#!/bin/bash
# CI's "Hold the tape path's -S text to its -c object" (tools/ci/correctness.tests), on a local build.
export PATH=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin:$PATH
unset SOURCE_DATE_EPOCH
C=${1:-/home/user/buster/build/compiler}
BUSTER_CORPUS=/home/user/corpus
CTS=/home/user/c-testsuite/tests/single-exec
cd /home/user/buster
corpus=(--predefines "$BUSTER_CORPUS/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
    -isystem "$BUSTER_CORPUS/headers/usr/lib/clang/23/include" -isystem "$BUSTER_CORPUS/headers/usr/local/include" -isystem "$BUSTER_CORPUS/headers/usr/include")
status=0
"$C" test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 599 --leave-ceiling 1 tests -- "${corpus[@]}" 2>&1 | tail -3; s=${PIPESTATUS[0]}; echo "tests: $s"; status=$((status|s))
"$C" test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 198 $CTS -- "${corpus[@]}" 2>&1 | tail -3; s=${PIPESTATUS[0]}; echo "cts: $s"; status=$((status|s))
"$C" test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 198 $CTS -- -g --tape "${corpus[@]}" 2>&1 | tail -3; s=${PIPESTATUS[0]}; echo "cts -g --tape: $s"; status=$((status|s))
musl="$BUSTER_CORPUS/libc/musl"
"$C" test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 1116 "$musl/src" -- -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
  -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$BUSTER_CORPUS/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" \
  -I "$BUSTER_CORPUS/musl-generated/obj/include" -I "$musl/include" 2>&1 | tail -3; s=${PIPESTATUS[0]}; echo "musl: $s"; status=$((status|s))
"$C" test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 1 "$BUSTER_CORPUS/sqlite" -- "${corpus[@]}" -DSQLITE_OMIT_LOAD_EXTENSION \
  -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I "$BUSTER_CORPUS/sqlite" 2>&1 | tail -3; s=${PIPESTATUS[0]}; echo "sqlite: $s"; status=$((status|s))
echo "status $status"
