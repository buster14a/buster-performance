#!/bin/bash
# mk-harness.sh NAME TREE [EXTRA_FLAGS...]: the record's direct_main.c harness around TREE's c_direct.c, built for
# the 9700X (-march=native there) with CI's staged clang and the product's flags; to bin/direct-NAME.
set -euo pipefail
W=$HOME/buster-fast-bench/3703-claude-emit
name=$1; src=$2; shift 2
mkdir -p "$W/bin"
cd "$src"
PATH="$(bash "$W/base/tools/ci/session-toolchain.sh" stage):$PATH"
flags=(-Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -fno-stack-protector -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF -DBUSTER_EXECUTABLE_UNIT -DBUSTER_HOST_STATIC=1 -ffunction-sections -O3 -g -static "$@")
clang -march=native "${flags[@]}" src/buster/compiler/c_direct.c "$W/direct_main.c" -o "$W/bin/direct-$name"
