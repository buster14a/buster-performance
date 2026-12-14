#!/bin/sh
# mk-tokdump.sh: builds tokdump against head and base trees.
set -e
cd "$(dirname "$0")"
CC=$(ls -d /root/.cache/buster/*/bin/clang 2>/dev/null | head -1)
[ -n "$CC" ] || CC=clang
FLAGS="-march=native -O1 -g -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-const-variable"
$CC $FLAGS -I/home/user/buster/src tokdump.c -o tokdump-head &
$CC $FLAGS -I/home/user/buster-base/src tokdump.c -o tokdump-base &
$CC $FLAGS -I/home/user/buster-oracle/src tokdump.c -o tokdump-oracle &
wait
