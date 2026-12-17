#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/0c-censuses-agy"
BIN="$DIR/bin"
RES="$DIR/results/4b"
CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang | head -n 1)"

EXCLUSIVE_OWNER=agy-0c-censuses \
EXCLUSIVE_TITLE="Wavefront 0C Sub-Census 4B: relink intra-page placements (0, +1088, +2112 B mod 4096)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5215" \
~/buster-fast-bench/exclusive.sh timeout -k 5 60 bash -c '
  set -euo pipefail
  CLANG="$1"; BIN="$2"; RES="$3"
  for pad in 0 1040 2096; do
    "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
      "$BIN/wf_cc_4b_p${pad}.o" -o "$BIN/buster-wf-cc-4b-p${pad}.tmp"
    mv "$BIN/buster-wf-cc-4b-p${pad}.tmp" "$BIN/buster-wf-cc-4b-p${pad}"
    nm -nS "$BIN/buster-wf-cc-4b-p${pad}" | grep -E " (wf_intern_batch_t1_2w|wf_intern_batch_t1_2w_dedup|wf_intern_resolve_t1_mask_cold|wf_intern_block|wf_eval_expr|wf_lex_tile_core)$" > "$RES/nm_4b_p${pad}.txt" || true
  done
  sha256sum "$BIN/buster-wf-cc-4b-p0" "$BIN/buster-wf-cc-4b-p1040" "$BIN/buster-wf-cc-4b-p2096" > "$RES/placements_v4.sha256"
  echo "=== RELINKED 4B PLACEMENTS ==="
  cat "$RES/placements_v4.sha256"
  head -n 20 "$RES"/nm_4b_p*.txt
' _ "$CLANG" "$BIN" "$RES"
