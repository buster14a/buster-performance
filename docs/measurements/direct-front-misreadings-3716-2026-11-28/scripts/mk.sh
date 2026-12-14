#!/bin/bash
# mk.sh NAME TREE: the harness (direct_main.c) around TREE's src/buster/compiler/c_direct.c for znver5, with the 9700X
# job's clang (staged in ~/.cache/buster/benchpress-clang) and the product's flags. From the step 3 record of #3703.
set -euo pipefail
W=$(cd "$(dirname "$0")" && pwd)
name=$1; src=$2
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p "$W/bin"
cd "$src"
flags=(-Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -fno-stack-protector -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF -DBUSTER_EXECUTABLE_UNIT -DBUSTER_HOST_STATIC=1 -ffunction-sections -O3 -g -static ${EXTRA_FLAGS:-})
"$clang" --version | head -1
"$clang" -march=znver5 "${flags[@]}" src/buster/compiler/c_direct.c "$W/direct_main.c" -o "$W/bin/direct-$name"
ls -la "$W/bin/direct-$name"
