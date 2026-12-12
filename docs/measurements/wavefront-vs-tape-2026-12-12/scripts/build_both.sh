#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/wf-vs-tape-agy"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
export EXCLUSIVE_OWNER=agy-wf-vs-tape
export EXCLUSIVE_LINK=antigravity-session-ca55cf90

echo "=== Toolchain ==="
"$CLANG" --version
uname -a

echo "=== 1. Building buster-main (tape) Release znver5 ==="
EXCLUSIVE_TITLE="Build buster main (tape) Release znver5" \
  "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 600 \
  bash -c "cd \"$BASE/buster-main\" && BUSTER_HOST_ARCH=znver5 ./build.sh --config Release"
cp -f "$BASE/buster-main/build/compiler" "$BASE/bin/compiler-tape"

echo "=== 2. Building buster-wf (wavefront-engine) Release znver5 ==="
EXCLUSIVE_TITLE="Build wavefront-engine Release znver5" \
  "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 120 \
  bash -c "cd \"$BASE/buster-wf\" && \
    \"$CLANG\" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc tools/wavefront/wf_driver.c -lm -o \"$BASE/bin/buster-wf\" && \
    \"$CLANG\" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -fuse-ld=lld -Isrc tools/wavefront/wf_driver.c -lm -o \"$BASE/bin/buster-wf-lld\" && \
    \"$CLANG\" -O2 -Wall -Wextra -Werror \"$BASE/scripts/runlist.c\" -o \"$BASE/bin/runlist\""

echo "=== Built binaries ==="
ls -lh "$BASE/bin/"
sha256sum "$BASE/bin/compiler-tape" "$BASE/bin/buster-wf" "$BASE/bin/buster-wf-lld" "$BASE/bin/runlist"
echo "=== Section layout check ==="
nm -n "$BASE/bin/buster-wf" | grep -E "wf_lower_function$|wf_encode_flush$|wf_intern_l2$|wf_compile_memory$" | head -n 10
echo "--- lld ---"
nm -n "$BASE/bin/buster-wf-lld" | grep -E "wf_lower_function$|wf_encode_flush$|wf_intern_l2$|wf_compile_memory$" | head -n 10
echo "BUILD_BOTH_DONE"
