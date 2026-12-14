#!/usr/bin/env bash
# usage: build.sh ARM [extra clang flags...]   (sources in $ROOT/src-ARM or $ROOT/src)
set -euo pipefail
ARM="$1"; shift
ROOT="$HOME/buster-fast-bench/4961-memo-claude"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
SRC="$ROOT/src/$ARM"
OUT="$ROOT/bin/$ARM"
mkdir -p "$OUT"
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror "$@" -I"$SRC/src" "$SRC/tools/wavefront/wf_driver.c" -o "$OUT/buster-wf" -lm &
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror "$@" -I"$SRC/src" -c "$SRC/tools/wavefront/wf_cc.c" -o "$OUT/wf_cc.o" &
wait
for pad in 0 1040 2096; do
  "$CLANG" -O2 -c -DWF_PAD_BYTES=$pad "$SRC/tools/wavefront/wf_pad.c" -o "$OUT/pad_$pad.o"
  "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info "$OUT/pad_$pad.o" "$OUT/wf_cc.o" -o "$OUT/buster-wf-cc-p$pad"
done
if [ ! -x "$ROOT/bin/wf_bench" ]; then
  "$CLANG" -O2 -Wall -Wextra -Werror "$SRC/tools/wavefront/wf_bench.c" -o "$ROOT/bin/wf_bench"
fi
if [ ! -x "$ROOT/bin/wf_gates" ]; then
  "$CLANG" -O2 -Wall -Wextra -Werror "$SRC/tools/wavefront/wf_gates.c" -o "$ROOT/bin/wf_gates"
fi
nm -n -S "$OUT/buster-wf-cc-p0" | grep -E " wf_" > "$OUT/nm_p0.txt"
echo "built $ARM"
