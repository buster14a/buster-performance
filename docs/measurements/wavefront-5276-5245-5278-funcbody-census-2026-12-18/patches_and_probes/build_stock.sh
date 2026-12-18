#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/census-5276-5245-5278-funcbody"
SRC="$DIR/src"
BIN="$DIR/bin"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
mkdir -p "$BIN" "$DIR/obj" "$DIR/out"

echo "Using clang: $CLANG"
"$CLANG" --version | head -n 2

# 1. wf_bench
"$CLANG" -O2 -Wall -Wextra -Werror "$SRC/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm

# 2. Stock buster-wf (no-pie, with -g for perf annotate / LBR / IBS)
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -no-pie -Wall -Wextra -Werror \
  -I"$SRC/src" "$SRC/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf-stock-g" -lm

# 3. Stock buster-wf-cc object (with -g for perf annotate on static driver, and without -g for exact production placements)
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
  -I"$SRC/src" -c "$SRC/tools/wavefront/wf_cc.c" -o "$DIR/obj/wf_cc_stock_g.o"
"$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
  "$DIR/obj/wf_cc_stock_g.o" -o "$BIN/buster-wf-cc-stock-g"

"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
  -I"$SRC/src" -c "$SRC/tools/wavefront/wf_cc.c" -o "$DIR/obj/wf_cc_stock.o"

for PAD in 0 1040 2096; do
  "$CLANG" -O2 -c -DWF_PAD_BYTES="$PAD" "$SRC/tools/wavefront/wf_pad.c" -o "$DIR/obj/pad_${PAD}.o"
  "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    "$DIR/obj/pad_${PAD}.o" "$DIR/obj/wf_cc_stock.o" -o "$BIN/buster-wf-cc-stock-p${PAD}"
  nm -nS "$BIN/buster-wf-cc-stock-p${PAD}" > "$DIR/out/nm_stock_p${PAD}.txt"
done

nm -nS "$BIN/buster-wf-stock-g" > "$DIR/out/nm_wf_stock_g.txt"
nm -nS "$BIN/buster-wf-cc-stock-g" > "$DIR/out/nm_wf_cc_stock_g.txt"
readelf -SW "$BIN/buster-wf-cc-stock-p0" > "$DIR/out/sections_stock_p0.txt"
echo "Stock builds complete:"
ls -lh "$BIN"
