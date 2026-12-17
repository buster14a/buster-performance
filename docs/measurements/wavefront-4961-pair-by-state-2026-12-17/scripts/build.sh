#!/usr/bin/env bash
# build.sh NAME: NAME_src -> NAME/buster-wf-cc-p{0,1040,2096}, with #5212's flags (wf-ceiling-agy/build_one.sh), CI's clang 23.1.4.
set -euo pipefail
DIR=~/buster-fast-bench/5266-claude
CLANG=/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
NAME="$1"
PADS="0 1040 2096"
SRC="$DIR/${NAME}_src"
OUT="$DIR/${NAME}"
mkdir -p "$OUT"
CFLAGS="-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I$SRC/src"
LDFLAGS_CC="-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start"
for PAD in $PADS; do
  "$CLANG" $CFLAGS -DWF_PAD_BYTES=$PAD -c "$SRC/tools/wavefront/wf_pad.c" -o "$OUT/wf_pad_${PAD}.o"
done
"$CLANG" $CFLAGS -c "$SRC/tools/wavefront/wf_cc.c" -o "$OUT/wf_cc.o"
for PAD in $PADS; do
  "$CLANG" $CFLAGS $LDFLAGS_CC "$OUT/wf_pad_${PAD}.o" "$OUT/wf_cc.o" -o "$OUT/buster-wf-cc-p${PAD}"
done
"$CLANG" --version | head -1
sha256sum "$OUT"/buster-wf-cc-p*
for PAD in $PADS; do
  echo "nm $NAME p$PAD"
  nm -S "$OUT/buster-wf-cc-p$PAD" | grep -E " (wf_cc_start|wf_eval_expr|wf_lower_function_body_fast|wf_lex_tile_core|wf_pp_expand_raw_to_tile|wf_encode_flush)$" || true
done
echo "build exit 0"
