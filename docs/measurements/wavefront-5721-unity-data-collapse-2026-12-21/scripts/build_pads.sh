#!/bin/bash
set -euo pipefail
W=$HOME/buster-fast-bench/5721-deepseek
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
F="-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra"
mkdir -p "$W/bin/pad"
( cd "$W/repo-base" && "$CLANG" $F -Isrc -c tools/wavefront/wf_cc.c -o "$W/bin/pad/base.o" ) &
( cd "$W/repo-head" && "$CLANG" $F -Isrc -c tools/wavefront/wf_cc.c -o "$W/bin/pad/head.o" ) &
wait
for n in 0 16 32 48 1040; do
  "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -c -DWF_PAD_BYTES=$n "$W/repo-head/tools/wavefront/wf_pad.c" -o "$W/bin/pad/pad-$n.o"
  for arm in base head; do
    "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
      "$W/bin/pad/pad-$n.o" "$W/bin/pad/$arm.o" -o "$W/bin/pad/$arm-$n"
  done
done
sha256sum "$W/bin"/pad/base-* "$W/bin"/pad/head-* "$W/bin/base/buster-wf-cc" "$W/bin/head/buster-wf-cc"
