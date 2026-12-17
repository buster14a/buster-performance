#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/0c-censuses-agy"
BIN="$DIR/bin"
RES="$DIR/results"
CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang | head -n 1)"

echo "[$(date -u +%T)] === PHASE 0: Build 4B intra-page placements (0, 1040, 2096) ==="
EXCLUSIVE_OWNER=agy-0c-censuses \
EXCLUSIVE_TITLE="Wavefront 0C Sub-Census 4B: intra-page hot_fe placements (0, 1040, 2096)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5215" \
~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  CLANG="$1"; DIR="$2"; BIN="$3"; RES="$4"
  for pad in 0 1040 2096; do
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DWF_HOT_FE_PAD="$pad" \
      -I"$DIR/tree_4b/src" -c "$DIR/tree_4b/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_4b_p${pad}.o"
    "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
      "$BIN/pad_4b_${pad}.o" "$BIN/wf_cc_4b_p${pad}.o" -o "$BIN/buster-wf-cc-4b-p${pad}"
    nm -nS "$BIN/buster-wf-cc-4b-p${pad}" | grep -E " (wf_intern_batch_t1_2w|wf_intern_batch_t1_2w_dedup|wf_intern_resolve_t1_mask_cold|wf_intern_block|wf_eval_expr|wf_lex_tile_core)$" > "$RES/4b/nm_4b_p${pad}.txt" || true
  done
  sha256sum "$BIN/buster-wf-cc-4b-p0" "$BIN/buster-wf-cc-4b-p1040" "$BIN/buster-wf-cc-4b-p2096" | tee "$RES/4b/placements_v3.sha256"
  head -n 20 "$RES/4b"/nm_4b_p*.txt
' _ "$CLANG" "$DIR" "$BIN" "$RES"

echo "[$(date -u +%T)] === PHASE 1: Sub-Census 4A callee-order memmove cycles ==="
bash "$DIR/scripts/run_4a_callee.sh"

echo "[$(date -u +%T)] === PHASE 2: Sub-Census 4D 7-corpus cold-call escape reason census ==="
bash "$DIR/scripts/run_4d.sh"

echo "[$(date -u +%T)] === PHASE 3: Sub-Census 4C 3-way complex-template census (Pass 1 + Pass 2) ==="
bash "$DIR/scripts/run_4c.sh"

echo "[$(date -u +%T)] === PHASE 4: Sub-Census 4B 2x2 T1M runtime control ==="
bash "$DIR/scripts/run_4b.sh"

echo "[$(date -u +%T)] === ALL_0C_CENSUSES_COMPLETE ==="
