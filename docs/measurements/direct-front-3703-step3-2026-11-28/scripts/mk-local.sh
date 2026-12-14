#!/bin/bash
# mk-local.sh NAME TREE [EXTRA FLAGS]: the harness around TREE's c_direct.c, built here with CI's clang for this
# machine, as local/direct-NAME.
set -euo pipefail
W=$(cd "$(dirname "$0")" && pwd)
name=$1; tree=$2; shift 2
clang=$(ls -d /root/.cache/buster/toolchain/*/llvm-*/bin | head -1)/clang
mkdir -p "$W/local"
cd "$tree"
"$clang" -march=native -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -fno-stack-protector -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF -DBUSTER_EXECUTABLE_UNIT -DBUSTER_HOST_STATIC=1 -ffunction-sections -O3 -g -static "$@" src/buster/compiler/c_direct.c "$W/direct_main.c" -o "$W/local/direct-$name"
