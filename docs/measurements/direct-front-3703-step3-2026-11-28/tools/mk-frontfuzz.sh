#!/bin/sh
# mk.sh [SANITIZE]: builds frontfuzz from the base and head trees (with -fsanitize=address,undefined when asked).
set -e
cd "$(dirname "$0")"
CC=$(ls -d /root/.cache/buster/*/bin/clang 2>/dev/null | head -1)
[ -n "$CC" ] || CC=clang
OPT="-O2"; OUT=frontfuzz
if [ -n "$1" ]; then OPT="-O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"; OUT=frontfuzz-san; fi
FLAGS="-march=native $OPT -g -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-const-variable"
$CC $FLAGS -I${BASE_TREE:-/home/user/buster-oracle}/src -DFRONT_NAME=front_base -c front_wrap.c -o front_base$1.o &
$CC $FLAGS -I/home/user/buster/src -DFRONT_NAME=front_head -c front_wrap.c -o front_head$1.o &
wait
$CC $FLAGS frontfuzz.c front_base$1.o front_head$1.o -o $OUT
