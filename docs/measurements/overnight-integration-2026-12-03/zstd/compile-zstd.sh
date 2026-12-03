#!/usr/bin/env bash
set -euo pipefail
compiler=$1; output=$(realpath -m "$2"); c=${BUSTER_FROZEN_CORPUS:?}
cd "${ZSTD_SRC:?}/build/single_file_libs"
"$compiler" --lanes 1 --predefines "$c/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$c/headers/usr/lib/clang/23/include" -isystem "$c/headers/usr/local/include" -isystem "$c/headers/usr/include" --tape -c zstd.c -o "$output"
