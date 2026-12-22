#!/usr/bin/env bash
# benchpress side: the shipped driver of tree `best` with today's flags and with the candidate set, at three placements (pinned clang), six builds at once.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"
F="-mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100"
for p in "" 48 1040; do
  h=""; [ -n "$p" ] && h="-DBUSTER_WF_HOT_PAD_BYTES=$p"
  scripts/buildcc.sh best best$p $h &
  scripts/buildcc.sh best bestf$p $h $F &
done; wait; ls -la bin-best*/buster-wf-cc
