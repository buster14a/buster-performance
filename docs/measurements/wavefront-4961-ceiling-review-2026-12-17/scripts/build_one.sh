#!/usr/bin/env bash
# build_one.sh NAME [PADS]: builds NAME_repo into NAME/ (buster-wf-cc-pN static, buster-wf), CI's clang 23.1.4.
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CLANG=/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
NAME="${1:-base}"
PADS="${2:-0 1040 2096}"
EXTRA="${3:-}"
SRC="$DIR/${NAME}_repo"
OUT="$DIR/${NAME}"
mkdir -p "$OUT"
CFLAGS="-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I$SRC/src $EXTRA"
LDFLAGS_CC="-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start"
LDFLAGS_DRV="-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info"
for PAD in $PADS; do
  "$CLANG" -O2 -DWF_PAD_BYTES=$PAD -c "$SRC/tools/wavefront/wf_pad.c" -o "$OUT/wf_pad_${PAD}.o"
done
"$CLANG" $CFLAGS -c "$SRC/tools/wavefront/wf_cc.c" -o "$OUT/wf_cc.o" &
"$CLANG" $CFLAGS -c "$SRC/tools/wavefront/wf_driver.c" -o "$OUT/wf_driver.o" &
wait
for PAD in $PADS; do
  "$CLANG" $CFLAGS $LDFLAGS_CC "$OUT/wf_pad_${PAD}.o" "$OUT/wf_cc.o" -o "$OUT/buster-wf-cc-p${PAD}"
done
"$CLANG" $CFLAGS $LDFLAGS_DRV "$OUT/wf_pad_0.o" "$OUT/wf_driver.o" -o "$OUT/buster-wf" -lm
if [ ! -x "$DIR/bin/wf_bench" ]; then
  mkdir -p "$DIR/bin"
  "$CLANG" -O2 -Wall -Wextra -Werror "$SRC/tools/wavefront/wf_bench.c" -o "$DIR/bin/wf_bench"
fi
echo "Built $NAME ($PADS)"
sha256sum "$OUT"/buster-wf-cc-p* "$OUT/buster-wf"
nm -S "$OUT/buster-wf-cc-p0" | grep -E " (wf_eval_expr|wf_lower_function_body_fast|wf_lex_tile_core|wf_pp_expand_raw_to_tile|wf_encode_flush)$" || true
echo "build exit 0"
