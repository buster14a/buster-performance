#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/0c-censuses-agy"
BIN="$DIR/bin"
CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang | head -n 1)"

echo "[$(date -u +%T)] === PHASE 2A: Rebuild fixed buster-wf-census4d ==="
EXCLUSIVE_OWNER=agy-0c-censuses \
EXCLUSIVE_TITLE="Wavefront 0C Sub-Census 4D: rebuild fixed bit-identical census4d binary" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5274" \
~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  CLANG="$1"; DIR="$2"; BIN="$3"
  "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -I"$DIR/tree_4d/src" -c "$DIR/tree_4d/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_4d.o"
  "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    "$BIN/wf_cc_4d.o" -o "$BIN/buster-wf-census4d"
  sha256sum "$BIN/buster-wf-census4d" | tee "$DIR/results/4d/census4d_v2.sha256"
' _ "$CLANG" "$DIR" "$BIN"

echo "[$(date -u +%T)] === PHASE 2B: Sub-Census 4D 7-corpus cold-call escape reason census ==="
bash "$DIR/scripts/run_4d.sh"

echo "[$(date -u +%T)] === PHASE 3: Sub-Census 4C 3-way complex-template census (Pass 1 + Pass 2) ==="
bash "$DIR/scripts/run_4c.sh"

echo "[$(date -u +%T)] === PHASE 4: Sub-Census 4B 2x2 T1M runtime control ==="
bash "$DIR/scripts/run_4b.sh"

echo "[$(date -u +%T)] === ALL_0C_CENSUSES_COMPLETE ==="
