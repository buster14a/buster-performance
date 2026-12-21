#!/usr/bin/env bash
# Supplementary RAD Debugger skip census (#5715): compiles raddbg_main.c with this host's system/GUI headers. These
# counts depend on those headers and are not a gate input; they are recorded for the arm review.
# usage: rad.sh BUSTER_WF RAD_TREE OUTDIR
set -euo pipefail
wf=${1:?usage: rad.sh BUSTER_WF RAD_TREE OUTDIR}
rad=${2:?}
out=${3:?}
mkdir -p "$out" "$rad/build"
out=$(cd "$out" && pwd)
cd "$rad/build"
# shellcheck disable=SC2046
exec "$wf" --census --census-skip-tsv "$out/rad.host.tsv" --no-write -w \
  -c -O0 -mcx16 \
  -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 \
  '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
  -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -I/usr/include/libpng16 -DWITH_GZFILEOP \
  -isystem /usr/lib/clang/23/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include \
  ../src/raddbg/raddbg_main.c > "$out/rad.host.log"
