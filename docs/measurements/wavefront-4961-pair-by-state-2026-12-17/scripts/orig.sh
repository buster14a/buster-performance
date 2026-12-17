#!/usr/bin/env bash
# orig.sh: the new wf_bench on #5212's original binaries (wf-ceiling-agy/base and cand, SHA-256 as its record's
# provenance_and_nm.txt), 11 rounds, the seven corpora at three placements, one locked run per cell.
set -uo pipefail
DIR=~/buster-fast-bench/5266-claude
AGY=~/buster-fast-bench/wf-ceiling-agy
OUT="$DIR/out/orig"
mkdir -p "$OUT"
sha256sum "$AGY"/base/buster-wf-cc-p* "$AGY"/cand/buster-wf-cc-p* > "$OUT/sha256.txt"
for PAD in 0 1040 2096; do
  for c in sqlite shell raddbg radbin lnk lua musl; do
    "$DIR/pair.sh" "$DIR/bin/wf_bench" "$OUT/p${PAD}_${c}.txt" 11 "$c" "base_$c" "$AGY/base/buster-wf-cc-p$PAD" "cand_$c" "$AGY/cand/buster-wf-cc-p$PAD"
  done
done
echo "orig done" > "$DIR/out/STATUS_ORIG"
