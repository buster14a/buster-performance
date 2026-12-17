#!/usr/bin/env bash
# recheck.sh: the five cells of #5212's own binaries whose after-itself ratio read more than 0.5 points from the
# recount: the new wf_bench twice more (11 rounds), then main's wf_bench once (7 rounds, one run per arm a round),
# interleaved cell by cell, one locked run each.
set -uo pipefail
DIR=~/buster-fast-bench/5266-claude
AGY=~/buster-fast-bench/wf-ceiling-agy
while [ ! -e "$DIR/out/STATUS_AA31B" ]; do sleep 5; done
OUT="$DIR/out/recheck"
mkdir -p "$OUT"
for cell in 0:lnk 1040:lnk 1040:radbin 0:lua 0:musl; do
  PAD="${cell%%:*}"; c="${cell##*:}"
  B="$AGY/base/buster-wf-cc-p$PAD"; C="$AGY/cand/buster-wf-cc-p$PAD"
  "$DIR/pair.sh" "$DIR/bin/wf_bench" "$OUT/new1_p${PAD}_${c}.txt" 11 "$c" "base_$c" "$B" "cand_$c" "$C"
  "$DIR/pair.sh" "$DIR/bin/wf_bench_main" "$OUT/old_p${PAD}_${c}.txt" 7 "$c" "base_$c" "$B" "cand_$c" "$C"
  "$DIR/pair.sh" "$DIR/bin/wf_bench" "$OUT/new2_p${PAD}_${c}.txt" 11 "$c" "base_$c" "$B" "cand_$c" "$C"
done
echo "recheck done" > "$DIR/out/STATUS_RECHECK"
