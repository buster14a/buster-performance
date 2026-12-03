#!/usr/bin/env bash
set -euo pipefail
compiler=$1; out=$(realpath -m "$2"); side=$3
c=${BUSTER_FROZEN_CORPUS:?}; cd "${ZSTD_SRC:?}"; mkdir -p "$out"
flags=(-std=gnu17 -march=znver5 -DZSTD_DISABLE_ASM=1 -DZSTD_LEGACY_SUPPORT=0 -Ilib -Ilib/common)
if [[ $side == clang ]]; then flags+=(-O2); else
    flags+=(--lanes 1 --predefines "$c/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -nostdinc -isystem "$c/headers/usr/lib/clang/23/include" -isystem "$c/headers/usr/local/include" -isystem "$c/headers/usr/include" --tape)
fi
for src in lib/common/*.c lib/compress/*.c lib/decompress/*.c lib/dictBuilder/*.c; do
    name=${src##*/}; "$compiler" "${flags[@]}" -c "$src" -o "$out/${name%.c}.o"
done
