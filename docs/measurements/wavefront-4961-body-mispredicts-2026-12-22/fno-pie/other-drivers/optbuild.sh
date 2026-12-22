#!/usr/bin/env bash
# benchpress side: optbuild.sh: buster-wf-opt of main with and without -fno-pie at three placements, six builds at once.
. "$HOME/buster-fast-bench/4961-ceiling-claude/scripts/corp.sh"
S="$ROOT/main"; F="-O3 -march=znver5 -fno-strict-aliasing -w -mllvm -enable-ipra -I$S/src"; L="-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start"
for p in "" 48 1040; do h=""; [ -n "$p" ] && h="-DBUSTER_WF_HOT_PAD_BYTES=$p"
  for v in main nopie; do x=""; [ $v = nopie ] && x="-fno-pie"; mkdir -p "$ROOT/bin-o$v$p"; "$CLANG" $F $h $x $L "$S/tools/wavefront/wf_opt_cc.c" -o "$ROOT/bin-o$v$p/buster-wf-opt" & done; done; wait
sha256sum "$ROOT"/bin-o*/buster-wf-opt | cut -c1-16 | sort -u | wc -l
