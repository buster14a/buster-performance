#!/usr/bin/env bash
# Gates for #4514: run from the repository root.
set -u
export PATH=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin:$PATH
C=$PWD/build/4514/corpus
L=build/4514/gates
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
   -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include)
run() { local name=$1; shift; local start=$(date +%s); "$@" > "$L/$name.txt" 2>&1; local st=$?; echo "$name exit=$st $(( $(date +%s) - start ))s" | tee -a "$L/summary.txt"; }
: > "$L/summary.txt"
run test-tape ./build/compiler test-tape
for v in "" -fPIC -fpic -fPIE -mavx2 -std=c23; do run "stream${v:-plain}" ./build/compiler test-tape-stream -w $v --expect-taken 951 tests/tape-stream/*.c; done
for f in 0 1 2; do run "stream-fault$f" ./build/compiler test-tape-stream -w --fault $f tests/tape-stream/*.c; done
run stream-ctestsuite ./build/compiler test-tape-stream -w --expect-taken 125 "${H[@]}" $(sed -n 's|^\([0-9][0-9]*\)$|build/c-testsuite/tests/single-exec/\1.c|p' tests/c-testsuite/subset.txt)
run differential-tests ./build/compiler test-tape --differential --jobs 4 --tape-ceiling 0 --tape-floor 651 --list $L/verdicts-tests.txt tests -- "${H[@]}"
run differential-ctestsuite ./build/compiler test-tape --differential --jobs 4 --tape-ceiling 0 --tape-floor 198 --list $L/verdicts-ctestsuite.txt build/c-testsuite/tests/single-exec -- "${H[@]}"
run assembly-tests ./build/compiler test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 650 --leave-ceiling 1 --list $L/texts-tests.txt tests -- "${H[@]}"
run assembly-ctestsuite ./build/compiler test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 198 build/c-testsuite/tests/single-exec -- "${H[@]}"
run assembly-ctestsuite-g ./build/compiler test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 198 build/c-testsuite/tests/single-exec -- -g --tape "${H[@]}"
musl="$C/libc/musl"
run assembly-musl ./build/compiler test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 1153 "$musl/src" -- -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
  -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$C/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" \
  -I "$C/musl-generated/obj/include" -I "$musl/include"
run assembly-sqlite ./build/compiler test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 1 "$C/sqlite" -- "${H[@]}" -DSQLITE_OMIT_LOAD_EXTENSION \
  -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I "$C/sqlite"
echo done >> "$L/summary.txt"
