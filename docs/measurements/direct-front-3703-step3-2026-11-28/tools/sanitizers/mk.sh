#!/bin/bash
# mk.sh KIND: test-direct's unity with a sanitizer (asan: address, undefined, bounds; msan: memory), from the last tree.
cd "$(dirname "$0")"
F="-march=native -I/home/user/buster/src -fwrapv -funsigned-char -fno-strict-aliasing -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF -DBUSTER_EXECUTABLE_UNIT -O1 -g -fno-omit-frame-pointer -fno-optimize-sibling-calls"
case "$1" in
  asan) SAN="-fsanitize=address,undefined,bounds -fsanitize-address-use-after-scope -fno-sanitize-recover=all";;
  msan) SAN="-fsanitize=memory -fsanitize-memory-track-origins=2";;
esac
clang $F $SAN /home/user/buster/src/buster/compiler/c_direct.c tmain.c -o tdirect-$1 -lm 2>&1 | grep -v "warning\|^ *[0-9]* |\|\^" | head -10
ls -la tdirect-$1 | cut -c20-80
