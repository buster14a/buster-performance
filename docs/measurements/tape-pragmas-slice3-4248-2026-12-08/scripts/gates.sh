#!/bin/bash
# usage: gates.sh OUT COMPILER_TREE
out=$1; tree=$2
BUSTER_CORPUS=/home/user/corpus
corpus=(--predefines "$BUSTER_CORPUS/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
    -isystem "$BUSTER_CORPUS/headers/usr/lib/clang/23/include" -isystem "$BUSTER_CORPUS/headers/usr/local/include" -isystem "$BUSTER_CORPUS/headers/usr/include")
mkdir -p $out; cp $tree/build/compiler $out/compiler; C=$out/compiler
cd /home/user/buster
for set in "tests" "build/c-testsuite/tests/single-exec"; do n=$(basename $set)
  $C test-tape --differential --jobs 4 --tape-ceiling 0 --tape-floor 0 "$set" -- "${corpus[@]}" > $out/diff-$n.txt 2>&1; echo "exit $?" >> $out/diff-$n.txt
done
$C test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 0 --leave-ceiling 1 tests -- "${corpus[@]}" > $out/asm-tests.txt 2>&1; echo "exit $?" >> $out/asm-tests.txt
$C test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 0 build/c-testsuite/tests/single-exec -- "${corpus[@]}" > $out/asm-cts.txt 2>&1; echo "exit $?" >> $out/asm-cts.txt
$C test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 0 build/c-testsuite/tests/single-exec -- -g --tape "${corpus[@]}" > $out/asm-cts-g.txt 2>&1; echo "exit $?" >> $out/asm-cts-g.txt
musl="$BUSTER_CORPUS/libc/musl"
$C test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 0 "$musl/src" -- -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
  -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$BUSTER_CORPUS/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" \
  -I "$BUSTER_CORPUS/musl-generated/obj/include" -I "$musl/include" > $out/asm-musl.txt 2>&1; echo "exit $?" >> $out/asm-musl.txt
$C test-tape --assembly --jobs 4 --tape-ceiling 0 --tape-floor 0 "$BUSTER_CORPUS/sqlite" -- "${corpus[@]}" -DSQLITE_OMIT_LOAD_EXTENSION \
  -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I "$BUSTER_CORPUS/sqlite" > $out/asm-sqlite.txt 2>&1; echo "exit $?" >> $out/asm-sqlite.txt
echo done > $out/DONE
