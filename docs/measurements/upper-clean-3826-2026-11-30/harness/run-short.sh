#!/bin/bash
# #3826: #3479's matched-entry short-call harness (../../short-trip-matmul-registers-3479-2026-11-30/harness, build.py)
# at znver5 alone (the x86-64 objects are main's byte for byte): images t-znver5/bench-PAD from the scalar, main and cand
# objects (../kernels/objects.sh), one locked run per image and round. Usage: ./run-short.sh ROUNDS_PER_RUN RUNS
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3826 EXCLUSIVE_TITLE="GitHub issue #3826: Tier 1 vzeroupper (short calls)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3826
sha256sum -c --quiet short-images.sha256
mkdir -p results-short
./znver5/bench-0 verify 1 > results-short/verify-znver5.txt
awk '{k=$3" "$4; if(!(k in d)) d[k]=$7; else if(d[k]!=$7) bad++} END{exit bad+0}' results-short/verify-znver5.txt
for run in $(seq 1 "$2"); do
 for pad in 0 16 32 48; do
  out=results-short/znver5-$pad-$run.txt
  "$HOME/buster-fast-bench/exclusive.sh" timeout 400 taskset -c 2 ./znver5/bench-$pad $pad "$1" > $out.tmp 2> results-short/znver5-$pad-$run.err
  awk '{k=$3" "$4; if(!(k in d)) d[k]=$7; else if(d[k]!=$7) bad++} END{exit bad+0}' $out.tmp
  mv $out.tmp $out
  sleep 10
 done
done
echo done > results-short/DONE
