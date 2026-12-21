#!/bin/bash
# Builds wf_opt_b2_test for base and head at three code placements (wf_pad.o linked first), as the
# cold-K-RA record (buster-performance wavefront-opt-b2-5620-cold-kra-2026-12-20) did.
set -eu
D=$(cd "$(dirname "$0")" && pwd)
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
mkdir -p "$D/bin"
"$CC" --version | head -1
for arm in base head; do
  for pad in 0 512 1024; do
    "$CC" -std=c17 -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -DWF_PAD_BYTES=$pad -c "$D/$arm/tools/wavefront/wf_pad.c" -o "$D/bin/pad_$pad.o"
    "$CC" -std=c17 -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -Wall -Wextra -Werror -Wno-unused-function \
      -I"$D/$arm/src" -I"$D/$arm/tools/wavefront" "$D/bin/pad_$pad.o" "$D/$arm/tools/wavefront/wf_opt_b2_test.c" -o "$D/bin/b2_${arm}_p$pad"
  done
done
sha256sum "$D"/bin/b2_*
echo "build exit 0"
