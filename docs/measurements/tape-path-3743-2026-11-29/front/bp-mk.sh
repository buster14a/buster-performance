#!/bin/bash
# mk.sh NAME [extra flags]: the front's harness from src/ here, for znver5 with the 9700X job's clang
set -euo pipefail
W=$(cd "$(dirname "$0")" && pwd)
name=$1; shift
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p "$W/bin"
"$clang" -march=znver5 -O3 -g -I"$W/src" -fwrapv -funsigned-char -fno-strict-aliasing -Wall -fno-stack-protector -static "$@" "$W/front_main.c" -o "$W/bin/front-$name"
ls -la "$W/bin/front-$name"
