#!/usr/bin/env bash
# benchpress side: buildcc.sh TREE OUTNAME [flags]: the shipped driver alone, into bin-OUTNAME.
set -euo pipefail
. "$HOME/buster-fast-bench/4961-ceiling-claude/scripts/corp.sh"
S="$ROOT/$1"; O="$ROOT/bin-$2"; shift 2; mkdir -p "$O"
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -mllvm -enable-ipra -I"$S/src" "$@" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start "$S/tools/wavefront/wf_cc.c" -o "$O/buster-wf-cc"
