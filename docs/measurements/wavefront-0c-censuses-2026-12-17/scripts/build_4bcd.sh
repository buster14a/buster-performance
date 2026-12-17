#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/0c-censuses-agy"
BIN="$DIR/bin"
RES="$DIR/results"
CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang | head -n 1)"

mkdir -p "$BIN" "$RES/4b" "$RES/4c" "$RES/4d"

EXCLUSIVE_OWNER=agy-0c-censuses \
EXCLUSIVE_TITLE="Wavefront 0C censuses: build 4B (3 placements + stats) + 4C + 4D" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5215" \
~/buster-fast-bench/exclusive.sh timeout -k 5 240 bash -c '
  set -euo pipefail
  CLANG="$1"; DIR="$2"; BIN="$DIR/bin"; RES="$DIR/results"
  echo "[build_4bcd] clang=$($CLANG --version | head -n 1)"

  # 4B: single wf_cc_4b.o linked at 3 intra-page placements (0, 1040, 2096) — ZERO code shift between 2x2 arms!
  "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -I"$DIR/tree_4b/src" -c "$DIR/tree_4b/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_4b.o"
  for pad in 0 1040 2096; do
    "$CLANG" -O2 -c -DWF_PAD_BYTES="$pad" "$DIR/tree_4b/tools/wavefront/wf_pad.c" -o "$BIN/pad_4b_${pad}.o"
    "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
      "$BIN/pad_4b_${pad}.o" "$BIN/wf_cc_4b.o" -o "$BIN/buster-wf-cc-4b-p${pad}"
    nm -nS "$BIN/buster-wf-cc-4b-p${pad}" | grep -E " (wf_intern_batch_t1_2w|wf_intern_batch_t1_2w_dedup|wf_intern_resolve_t1_mask_cold|wf_intern_block|wf_eval_expr|wf_lex_tile_core)$" > "$RES/4b/nm_4b_p${pad}.txt" || true
  done
  # 4B: --perf-stages driver (with --unity, --t1m-unity-shift, --t1m-dedup, Pass 4 L2D + SWPF MAB)
  "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -I"$DIR/tree_4b/src" "$DIR/tree_4b/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf-4b" -lm
  # 4B: stats accounting binary (dynamic so fprintf/fflush works cleanly, exact same T1M logic!)
  "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DBUSTER_WF_4B_STATS \
    -I"$DIR/tree_4b/src" "$DIR/tree_4b/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-cc-4b-stats"

  # 4C: complex-template 3-way census binary
  "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -I"$DIR/tree_4c/src" "$DIR/tree_4c/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-census4c"

  # 4D: cold-call escape reason census binary
  "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -I"$DIR/tree_4d/src" "$DIR/tree_4d/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-census4d"

  sha256sum "$BIN/buster-wf-cc-4b-p0" "$BIN/buster-wf-cc-4b-p1040" "$BIN/buster-wf-cc-4b-p2096" \
            "$BIN/buster-wf-4b" "$BIN/buster-wf-cc-4b-stats" \
            "$BIN/buster-wf-census4c" "$BIN/buster-wf-census4d" | tee "$RES/build_4bcd.sha256"
  echo "=== 4B placement symbols ==="
  head -n 20 "$RES/4b/nm_4b_p"*.txt
  echo "=== BUILD_4BCD_OK ==="
' _ "$CLANG" "$DIR"
