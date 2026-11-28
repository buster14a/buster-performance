#!/bin/bash
# mkh.sh NAME TREE [FLAGS...]: the record's harness around TREE's c_direct.c, built here for the container's CPU.
set -euo pipefail
S=/tmp/claude-0/-home-user-buster/c3779bd0-4a85-5c44-874e-02cc20f95b86/scratchpad
H=/home/user/buster-performance/docs/measurements/direct-redesign-2850-2026-11-28/scripts/direct_main.c
name=$1; src=$2; shift 2
mkdir -p $S/bin
cd "$src"
PATH="$(bash /home/user/buster/tools/ci/session-toolchain.sh stage):$PATH"
clang -march=znver5 -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -fno-stack-protector -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF -DBUSTER_EXECUTABLE_UNIT -DBUSTER_HOST_STATIC=1 -ffunction-sections -O3 -g -static "$@" src/buster/compiler/c_direct.c "$H" -o "$S/bin/direct-$name"
