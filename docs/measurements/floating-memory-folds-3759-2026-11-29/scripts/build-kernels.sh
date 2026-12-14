#!/usr/bin/env bash
# build-kernels.sh MARCH: #2743's 25 kernels (src/kernels.c) by clang -O2 and by main's (BASE) and PR #3759's (HEAD)
# --tier1, with the default passes and with +unroll, all with -O2 -ffp-contract=on; each linked with clang -O2's harness
# behind 0, 16, 32 and 48 bytes of padding. Environment: BASE, HEAD, CLANG. Run under the 9700X lock.
set -u
MARCH=$1
cd "$(dirname "$0")"
O=out/$MARCH
mkdir -p $O
$CLANG -O2 -Wall -Wextra -c src/harness.c -o $O/harness.o || exit 1
for pad in 0 16 32 48; do
    printf '.text\n.p2align 4\n.skip %s, 0xcc\n.section .note.GNU-stack,"",@progbits\n' "$pad" > $O/pad$pad.S
    $CLANG -c $O/pad$pad.S -o $O/pad$pad.o || exit 1
done
build_one()
{
    name=$1
    shift
    if "$@" -O2 -ffp-contract=on -march=$MARCH -c src/kernels.c -o $O/k-$name.o 2> $O/k-$name.log; then
        for pad in 0 16 32 48; do
            $CLANG $O/harness.o $O/pad$pad.o $O/k-$name.o -o $O/p$pad-$name -lm || echo "LINK FAILED $name $pad"
        done
        echo "built $name"
    else
        echo "COMPILE FAILED $name: $(head -3 $O/k-$name.log)"
    fi
}
build_one clang $CLANG
build_one base $BASE --tier1 --tier1-strict --verify
build_one head $HEAD --tier1 --tier1-strict --verify
build_one base-unroll $BASE --tier1 --tier1-strict --verify --tier1-passes=+unroll
build_one head-unroll $HEAD --tier1 --tier1-strict --verify --tier1-passes=+unroll
sha256sum $O/k-*.o $O/harness.o > $O/sha256.txt
