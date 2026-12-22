#!/usr/bin/env bash
# benchpress side: the shipped driver of trees base and head at three hot-section placements, pinned clang, six builds at once.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"
for t in base head; do for p in "" 48 1040; do h=""; [ -n "$p" ] && h="-DBUSTER_WF_HOT_PAD_BYTES=$p"; scripts/buildcc.sh $t $t$p $h & done; done; wait
sha256sum bin-*/buster-wf-cc
