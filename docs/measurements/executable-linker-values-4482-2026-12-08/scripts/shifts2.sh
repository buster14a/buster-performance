#!/bin/bash
# shifts2.sh NAME...: each variant's tree (mkr.sh's, built) linked again with 16, 32 and 48 bytes of padding before
# executable_benchmark.c's code (./build.sh shifts), which moves its code within its 64-byte lines, kept as
# rf/compiler-NAMEsSHIFT. A hold of the lock a variant.
cd ~/buster-fast-bench/4482-claude || exit 1
. ./env.sh
for name in "$@"; do
    (cd rf/tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1200 ./build.sh shifts --config Release ../shifts2-$name executable_benchmark.c 16 32 48) > rf/shifts2-$name.log 2>&1 || { echo "failure $name" >> rf/shifts2.status; continue; }
    for s in 16 32 48; do cp rf/shifts2-$name/compiler-$s rf/compiler-${name}s$s; done
    sha256sum rf/compiler-${name}s16 rf/compiler-${name}s32 rf/compiler-${name}s48 >> rf/shift2.sha256
    echo "ok $name" >> rf/shifts2.status
done
