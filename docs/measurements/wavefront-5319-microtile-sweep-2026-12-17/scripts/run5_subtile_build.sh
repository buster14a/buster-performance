#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/5319-agy"
REPO="$BASE/repo"
SUB="$BASE/subtile_probe"
mkdir -p "$SUB/bin" "$BASE/out/subtile_probe"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"

for S in 49152 16384 8192 4096 2048; do
  "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -DBUSTER_WF_PP_SUBTILE_CAP=${S}u -I"$REPO/src" "$REPO/tools/wavefront/wf_driver.c" \
    -o "$SUB/bin/buster-wf-sub${S}" -lm
  "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static \
    -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    -DBUSTER_WF_PP_SUBTILE_CAP=${S}u -I"$REPO/src" "$REPO/tools/wavefront/wf_cc.c" \
    -o "$SUB/bin/buster-wf-cc-sub${S}"
done
ls -la "$SUB/bin/"
