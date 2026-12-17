#!/usr/bin/env bash
# build_one.sh NAME: builds the checkout DIR/NAME into DIR/bin_NAME (buster-wf-cc-pPAD static, buster-wf), CI's clang 23.1.4.
set -euo pipefail
DIR=~/buster-fast-bench/5331-claude
CLANG=/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
NAME="$1"
PADS="0 1040 2096"
SRC="$DIR/$NAME"
OUT="$DIR/bin_$NAME"
mkdir -p "$OUT"
CFLAGS="-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I$SRC/src"
LDFLAGS_CC="-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start"
for PAD in $PADS; do
  "$CLANG" -O2 -DWF_PAD_BYTES=$PAD -c "$SRC/tools/wavefront/wf_pad.c" -o "$OUT/wf_pad_${PAD}.o"
done
"$CLANG" $CFLAGS -c "$SRC/tools/wavefront/wf_cc.c" -o "$OUT/wf_cc.o" &
"$CLANG" $CFLAGS -c "$SRC/tools/wavefront/wf_driver.c" -o "$OUT/wf_driver.o" &
wait
for PAD in $PADS; do
  "$CLANG" $CFLAGS $LDFLAGS_CC "$OUT/wf_pad_${PAD}.o" "$OUT/wf_cc.o" -o "$OUT/buster-wf-cc-p${PAD}"
done
"$CLANG" $CFLAGS "$OUT/wf_pad_0.o" "$OUT/wf_driver.o" -o "$OUT/buster-wf" -lm
mkdir -p "$DIR/bin"
[ -x "$DIR/bin/wf_bench" ] || "$CLANG" -O2 -Wall -Wextra -Werror "$SRC/tools/wavefront/wf_bench.c" -o "$DIR/bin/wf_bench"
echo "Built $NAME at $(git -C "$SRC" rev-parse HEAD)"
sha256sum "$OUT"/buster-wf-cc-p* "$OUT/buster-wf"
for PAD in $PADS; do echo "p$PAD:"; nm "$OUT/buster-wf-cc-p$PAD" | grep -E " (wf_lex_tile|wf_lex_tile_core|wf_handle_directive|wf_pp_expand_tile|wf_pp_eval_if_cold|wf_lower_function_body_fast)$" || true; done
