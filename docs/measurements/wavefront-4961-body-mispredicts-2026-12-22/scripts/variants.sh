#!/usr/bin/env bash
# benchpress side: variants.sh TREE "FLAGVALUES" [define]: the stage driver and the shipped driver of one tree at each flag value, eight builds at once, into bin-TREE_VALUE.
. "$HOME/buster-fast-bench/4961-ceiling-claude/scripts/corp.sh"
S="$ROOT/$1"; def="${3:-BUSTER_WF_FBX}"; export S ROOT CLANG def t="$1"
F="-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -mllvm -enable-ipra -I$S/src"; export F
one() { v=$1; k=$2; O="$ROOT/bin-${t}_$v"; mkdir -p "$O"
  if [ "$k" = s ]; then "$CLANG" $F -D$def=$v -g "$S/tools/wavefront/wf_driver.c" -o "$O/buster-wf" -lm
  else "$CLANG" $F -D$def=$v -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start "$S/tools/wavefront/wf_cc.c" -o "$O/buster-wf-cc"; fi || echo "build $v $k failed"; }
export -f one
for v in $2; do echo "$v s"; [ -n "${STAGEONLY:-}" ] || echo "$v c"; done | xargs -P 8 -L1 bash -c 'one $0 $1' 2>&1 | grep -E "error|failed" | head
ls -d "$ROOT"/bin-"$t"_* | wc -l
