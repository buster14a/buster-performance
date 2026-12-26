#!/bin/bash
# Documented bootstrap of ftlc (docs/build.md) from g++-14, no network. Usage: build-ftlc.sh SRC_TOP
set -euo pipefail
cd "$1"
flags="-std=c++23 -O3 -Wall -Wextra -Wno-unused-parameter"
mkdir -p build/gen
t() { local s=$(date +%s.%N); "$@"; local e=$(date +%s.%N); echo "TIME $(echo "$e - $s" | bc) :: ${*:0:3}..."; }
t g++-14 -std=c++23 -O2 src/tools/mkembed.cpp -o build/mkembed
build/mkembed src build/gen
t g++-14 -std=c++23 -O1 -Isrc -Ibuild/gen src/tools/mkimage.cpp -o build/mkimage
build/mkimage build/gen/libimage.bin build/gen/libimage_embed.cpp
t g++-14 -std=c++23 -O0 -w -Isrc -Ibuild/gen src/unity.cpp -static -o build/stage0
t build/stage0 $flags -Isrc -Ibuild/gen src/unity.cpp -static -o build/stage1
top=$PWD; rm -rf build/rtmemo; mkdir -p build/rtmemo; n=0
for f in src/tools/train/*.c src/tools/train/*.cpp; do for o in -O0 -O3; do n=$((n+1)); mkdir -p build/rtmemo/$n
  (cd build/rtmemo && FTLC_RTMEMO_RECORD="$PWD/$n" FTLC_NOCACHE=1 "$top/build/stage1" $o "$top/$f" -o /dev/null); done; done
build/mkembed --rtmemo build/rtmemo build/gen
memo=-DFTLC_RTMEMO_IMAGE=$(sha256sum build/gen/rtmemo.inc | cut -c1-64)
t build/stage1 $flags $memo -Isrc -Ibuild/gen src/unity.cpp -static -o build/stage2
t build/stage2 $flags $memo -Isrc -Ibuild/gen src/unity.cpp -static -o build/stage3
cmp build/stage2 build/stage3 && echo "stage2 == stage3"
sha256sum build/stage2; grep x64-linux checksums.txt
echo BUILD-DONE
