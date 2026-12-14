#!/usr/bin/env bash
# usage: pgo.sh TREE OUT : profile-instrumented builds, training (train.sh: never sqlite3.c), profile-use builds
set -euo pipefail
tree="$1"; out="$2"
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
D=$HOME/buster-fast-bench/wf-4961-claude
F="-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc"
mkdir -p "$out"; rm -rf "$out/prof"; mkdir -p "$out/prof"
cd "$tree"
$CC $F -fprofile-instr-generate -D_exit=exit -static tools/wavefront/wf_cc.c -o "$out/cc-gen"
$CC $F -fprofile-instr-generate -D_exit=exit tools/wavefront/wf_driver.c -o "$out/drv-gen" -lm
LLVM_PROFILE_FILE="$out/prof/cc-%p.profraw" $D/train.sh "$out/cc-gen"
LLVM_PROFILE_FILE="$out/prof/drv-%p.profraw" $D/train.sh "$out/drv-gen"
/usr/bin/llvm-profdata merge -o "$out/cc.profdata" "$out"/prof/cc-*.profraw
/usr/bin/llvm-profdata merge -o "$out/drv.profdata" "$out"/prof/drv-*.profraw
$CC $F -fprofile-instr-use="$out/cc.profdata" -Wno-backend-plugin -c tools/wavefront/wf_cc.c -o "$out/wf_cc.o"
$CC -O2 -c -DWF_PAD_BYTES=0 $D/wf_pad.c -o "$out/pad.o"
$CC -static "$out/pad.o" "$out/wf_cc.o" -o "$out/buster-wf-cc"
$CC $F -g -fprofile-instr-use="$out/drv.profdata" -Wno-backend-plugin tools/wavefront/wf_driver.c -o "$out/buster-wf" -lm
ls -la "$out"/*.profdata "$out/buster-wf-cc" "$out/buster-wf" | awk "{print \$5, \$9}"
