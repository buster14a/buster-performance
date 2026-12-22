#!/usr/bin/env bash
# benchpress side: flagset.sh TREE NAME "EXTRA FLAGS" "PADS": both drivers of a tree with extra flags at several hot-section placements, all at once, into bin-NAME[PAD].
. "$HOME/buster-fast-bench/4961-ceiling-claude/scripts/corp.sh"
S="$ROOT/$1"; N="$2"; X="$3"
F="-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -mllvm -enable-ipra -I$S/src"
L="-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start"
for p in $4; do
  O="$ROOT/bin-$N"; h=""; [ "$p" = 0 ] || { O="$O$p"; h="-DBUSTER_WF_HOT_PAD_BYTES=$p"; }; mkdir -p "$O"
  "$CLANG" $F $h $X -g "$S/tools/wavefront/wf_driver.c" -o "$O/buster-wf" -lm &
  "$CLANG" $F $h $X $L "$S/tools/wavefront/wf_cc.c" -o "$O/buster-wf-cc" &
done; wait
for p in $4; do O="$ROOT/bin-$N"; [ "$p" = 0 ] || O="$O$p"; ls "$O"/buster-wf "$O"/buster-wf-cc >/dev/null || exit 1; done
size "$ROOT/bin-$N/buster-wf-cc" | tail -1
