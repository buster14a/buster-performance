#!/bin/bash
set -eu
D=$(cd "$(dirname "$0")" && pwd)
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
for arm in lean; do
  for pad in 0 512 1024; do
    "$CC" -std=c17 -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -DWF_PAD_BYTES=$pad -c "$D/$arm/tools/wavefront/wf_pad.c" -o "$D/bin/pad_$pad.o"
    "$CC" -std=c17 -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -Wall -Wextra -Werror -Wno-unused-function \
      -I"$D/$arm/src" -I"$D/$arm/tools/wavefront" "$D/bin/pad_$pad.o" "$D/$arm/tools/wavefront/wf_opt_b2_test.c" -o "$D/bin/b2_${arm}_p$pad"
  done
done
for f in sqlite3 lvm raddbg; do taskset -c 2 "$D/bin/b2_lean_p0" --dump "$D/inputs/$f.wfir" --verify --dump-mop "$D/out/lean_$f.wfmop" 2>&1 | grep -E '^\[VERIFY|FAIL' | sed 's/ w_sfold.*//'; done
sha256sum "$D"/out/head_*.wfmop "$D"/out/lean_*.wfmop
echo "build exit 0"
