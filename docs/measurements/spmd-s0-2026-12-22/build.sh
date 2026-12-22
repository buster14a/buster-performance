#!/bin/sh
# build.sh OUT BUSTER ISPC: OUT/s0-{v4,znver5}-{0,16,32,48}, the last number the bytes that every kernel is moved by.
# BUSTER is a checkout of buster (for hand_matmul_f32), ISPC the ispc 1.32.0 binary. CLANG, OBJCOPY and NM can be set.
set -eu
OUT=$1
BUSTER=$2
ISPC=$3
CLANG=${CLANG:-clang}
OBJCOPY=${OBJCOPY:-llvm-objcopy}
NM=${NM:-llvm-nm}
cd "$(dirname "$0")/src"
mkdir -p "$OUT"
WARN="-Wall -Wextra -Werror -Wno-unused-parameter"
ONE="-O2 -fno-vectorize -fno-slp-vectorize -fno-unroll-loops -falign-functions=16 $WARN"
for pad in 0 16 32 48; do
    "$CLANG" -c -DPAD=$pad pad.S -o "$OUT/pad-$pad.o"
done
"$CLANG" -O2 -march=x86-64-v2 -ffp-contract=off $WARN -c main.c -o "$OUT/main.o"
for arch in v4 znver5; do
    case $arch in
        v4) march=x86-64-v4 target=avx512skx cpu= extra="-mavx512vbmi -mavx512vbmi2 -mgfni -mvpclmulqdq -mavx512bitalg -mavx512vpopcntdq" ;;
        znver5) march=znver5 target=avx512icl cpu=--cpu=znver5 extra= ;;
    esac
    dir=$OUT/$arch
    mkdir -p "$dir"
    for f in serial model moves extra; do
        "$CLANG" $ONE -march=$march -c $f.c -o "$dir/$f.o"
    done
    for f in plain hand; do
        "$CLANG" -O3 -march=$march -falign-functions=16 $WARN -c $f.c -o "$dir/$f.o"
    done
    # The matrix kernel alone is called from this file; the features beyond v4 are for its other functions.
    "$CLANG" -O3 -march=$march $extra -falign-functions=16 -c "$BUSTER/tests/wavefront/opt_bench/track2_hand.c" -o "$dir/matmul.o"
    for width in 16 32 64; do
        "$ISPC" --target=$target-x$width $cpu -O3 --pic --woff -DWIDTH=$width kernels.ispc -o "$dir/ispc-$width.o"
    done
    kernels="$dir/serial.o $dir/plain.o $dir/model.o $dir/moves.o $dir/extra.o $dir/hand.o $dir/matmul.o $dir/ispc-16.o $dir/ispc-32.o $dir/ispc-64.o"
    for o in $kernels; do
        # Sections aligned to more than 16 would swallow the pad.
        "$OBJCOPY" --set-section-alignment .text=16 "$o"
    done
    for pad in 0 16 32 48; do
        "$CLANG" -static -o "$OUT/s0-$arch-$pad" "$OUT/pad-$pad.o" $kernels "$OUT/main.o" -lm
    done
    # The bytes of each function of the model, for the rule that prefers the smaller code.
    "$NM" -S "$dir/model.o" | while read -r at size type name; do
        [ -n "$name" ] && [ "$type" = T ] && printf '%s\t%d\n' "$name" "0x$size"
    done > "$OUT/sizes-$arch.tsv" || true
done
