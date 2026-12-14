#!/bin/bash
# mk2.sh NAME TREE [EXTRA_FLAGS...]: the harness (direct_main.c) around TREE's c_direct.c, for znver5 (shipped to the
# 9700X) and for this machine (.native, to make dumps and check here), with CI's clang and the product's flags.
set -euo pipefail
W=$(cd "$(dirname "$0")" && pwd)
name=$1; src=$2; shift 2
mkdir -p "$W/bin"
PATH="$(cat /home/user/work/toolchain.path):$PATH"
cd "$src"
flags=(-Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -fno-stack-protector -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF -DBUSTER_EXECUTABLE_UNIT -DBUSTER_HOST_STATIC=1 -ffunction-sections -O3 -g -static "$@")
clang -march=znver5 "${flags[@]}" src/buster/compiler/c_direct.c "$W/direct_main.c" -o "$W/bin/direct-$name" &
clang -march=native "${flags[@]}" src/buster/compiler/c_direct.c "$W/direct_main.c" -o "$W/bin/direct-$name.native" &
wait
