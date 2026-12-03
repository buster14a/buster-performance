#!/usr/bin/env bash
set -euo pipefail
bin=$1; mode=$2; src=$3; output=$4; shift 4
corpus=${BUSTER_FROZEN_CORPUS:?set BUSTER_FROZEN_CORPUS}
extra=()
case $mode in tier0) extra=(--no-direct);; tier1) extra=(--tier1);; direct) ;; *) exit 2;; esac
"$bin" --lanes 1 --predefines "$corpus/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include" "${extra[@]}" "$@" -c "$src" -o "$output"
